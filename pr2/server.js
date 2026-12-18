const express = require("express");
const Database = require("better-sqlite3");
const path = require("path");

const PORT = process.env.PORT || 3000;
const DB_PATH = process.env.DB_PATH || path.join(__dirname, "icu.db");
const BEDS = [101, 102, 103, 104, 105, 106];

/* ---------- Database ---------- */

const db = new Database(DB_PATH);
db.pragma("journal_mode = WAL");

db.exec(`
  CREATE TABLE IF NOT EXISTS patients (
    id             INTEGER PRIMARY KEY,
    name           TEXT    NOT NULL,
    age            INTEGER NOT NULL,
    diagnosis      TEXT    NOT NULL DEFAULT '',
    bed            INTEGER UNIQUE,
    temperature    REAL    NOT NULL,
    heart_rate     REAL    NOT NULL,
    oxygen         REAL    NOT NULL,
    blood_pressure REAL    NOT NULL,
    updated_by     TEXT,
    updated_at     TEXT,
    created_at     TEXT
  );

  CREATE TABLE IF NOT EXISTS meta (
    key   TEXT PRIMARY KEY,
    value TEXT
  );
`);

// Sample patients are added only once, on the very first run.
// After that, deleting every patient will NOT bring them back.
const seeded = db.prepare("SELECT value FROM meta WHERE key = 'seeded'").get();
if (!seeded) {
  const now = new Date().toISOString();
  const insert = db.prepare(`
    INSERT INTO patients
      (id, name, age, diagnosis, bed, temperature, heart_rate, oxygen, blood_pressure,
       updated_by, updated_at, created_at)
    VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 'System', ?, ?)
  `);
  insert.run(1, "Omar Ali", 45, "Respiratory", 101, 37, 82, 98, 120, now, now);
  insert.run(2, "Mona Hassan", 60, "Cardiac", 102, 38.6, 118, 88, 150, now, now);
  db.prepare("INSERT INTO meta (key, value) VALUES ('seeded', '1')").run();
}

/* ---------- Helpers ---------- */

function toPatient(r) {
  return {
    id: r.id,
    name: r.name,
    age: r.age,
    diagnosis: r.diagnosis,
    bed: r.bed || 0,
    temperature: r.temperature,
    heartRate: r.heart_rate,
    oxygen: r.oxygen,
    bloodPressure: r.blood_pressure,
    updatedBy: r.updated_by,
    updatedAt: r.updated_at
  };
}

function vitalsError(v) {
  const keys = ["temperature", "heartRate", "oxygen", "bloodPressure"];
  for (const k of keys) {
    if (typeof v[k] !== "number" || !Number.isFinite(v[k])) {
      return "Please fill in all vital signs.";
    }
  }
  if (v.temperature < 25 || v.temperature > 45) return "Temperature must be between 25 and 45 °C.";
  if (v.heartRate < 20 || v.heartRate > 250) return "Heart rate must be between 20 and 250 BPM.";
  if (v.oxygen < 40 || v.oxygen > 100) return "SpO2 must be between 40 and 100%.";
  if (v.bloodPressure < 30 || v.bloodPressure > 300) return "Blood pressure must be between 30 and 300.";
  return "";
}

// returns null (no bed), a valid bed number, or undefined (invalid)
function parseBed(value) {
  const n = Number(value || 0);
  if (!n) return null;
  return BEDS.includes(n) ? n : undefined;
}

function constraintMessage(err) {
  const msg = String(err.message || "");
  if (msg.includes("patients.bed")) return "This bed is already occupied.";
  if (msg.includes("patients.id")) return "This patient ID already exists.";
  return "Conflict with existing data.";
}

/* ---------- App ---------- */

const app = express();
app.use(express.json({ limit: "50kb" }));
app.use(express.static(path.join(__dirname, "public")));

// Role check (done on the server, not only in the page)
const need = (...roles) => (req, res, next) => {
  const role = req.get("X-Role");
  if (!roles.includes(role)) {
    return res.status(403).json({ error: "Only " + roles.join(" / ") + " can do this." });
  }
  req.role = role;
  next();
};

const anyRole = need("Doctor", "Nurse");

// List all patients
app.get("/api/patients", anyRole, (req, res) => {
  const rows = db.prepare("SELECT * FROM patients ORDER BY id").all();
  res.json(rows.map(toPatient));
});

// Nurse: add a patient
app.post("/api/patients", need("Nurse"), (req, res) => {
  const b = req.body || {};
  const id = Number(b.id);
  const age = Number(b.age);
  const name = typeof b.name === "string" ? b.name.trim() : "";
  const bed = parseBed(b.bed);
  const vitals = {
    temperature: b.temperature,
    heartRate: b.heartRate,
    oxygen: b.oxygen,
    bloodPressure: b.bloodPressure
  };

  if (!Number.isInteger(id) || id < 1) return res.status(400).json({ error: "Please enter a valid patient ID." });
  if (!name || name.length > 100) return res.status(400).json({ error: "Please enter the patient name." });
  if (!Number.isInteger(age) || age < 1 || age > 130) return res.status(400).json({ error: "Please enter a valid age." });
  if (bed === undefined) return res.status(400).json({ error: "Invalid bed." });

  const err = vitalsError(vitals);
  if (err) return res.status(400).json({ error: err });

  const now = new Date().toISOString();
  try {
    db.prepare(`
      INSERT INTO patients
        (id, name, age, diagnosis, bed, temperature, heart_rate, oxygen, blood_pressure,
         updated_by, updated_at, created_at)
      VALUES (?, ?, ?, '', ?, ?, ?, ?, ?, ?, ?, ?)
    `).run(id, name, age, bed, vitals.temperature, vitals.heartRate, vitals.oxygen,
           vitals.bloodPressure, req.role, now, now);
  } catch (e) {
    if (String(e.code).startsWith("SQLITE_CONSTRAINT")) {
      return res.status(409).json({ error: constraintMessage(e) });
    }
    console.error(e);
    return res.status(500).json({ error: "Server error." });
  }

  res.status(201).json({ ok: true });
});

// Nurse: update readings + bed (never touches the diagnosis)
app.patch("/api/patients/:id/vitals", need("Nurse"), (req, res) => {
  const id = Number(req.params.id);
  const b = req.body || {};
  const bed = parseBed(b.bed);
  const vitals = {
    temperature: b.temperature,
    heartRate: b.heartRate,
    oxygen: b.oxygen,
    bloodPressure: b.bloodPressure
  };

  if (bed === undefined) return res.status(400).json({ error: "Invalid bed." });
  const err = vitalsError(vitals);
  if (err) return res.status(400).json({ error: err });

  try {
    const info = db.prepare(`
      UPDATE patients
      SET temperature = ?, heart_rate = ?, oxygen = ?, blood_pressure = ?, bed = ?,
          updated_by = ?, updated_at = ?
      WHERE id = ?
    `).run(vitals.temperature, vitals.heartRate, vitals.oxygen, vitals.bloodPressure,
           bed, req.role, new Date().toISOString(), id);

    if (info.changes === 0) {
      return res.status(404).json({ error: "This patient no longer exists." });
    }
  } catch (e) {
    if (String(e.code).startsWith("SQLITE_CONSTRAINT")) {
      return res.status(409).json({ error: constraintMessage(e) });
    }
    console.error(e);
    return res.status(500).json({ error: "Server error." });
  }

  res.json({ ok: true });
});

// Doctor: write / edit the diagnosis only
app.patch("/api/patients/:id/diagnosis", need("Doctor"), (req, res) => {
  const id = Number(req.params.id);
  const diagnosis = typeof req.body?.diagnosis === "string" ? req.body.diagnosis.trim() : "";

  if (!diagnosis || diagnosis.length > 500) {
    return res.status(400).json({ error: "Please write a diagnosis." });
  }

  const info = db.prepare(`
    UPDATE patients SET diagnosis = ?, updated_by = ?, updated_at = ? WHERE id = ?
  `).run(diagnosis, req.role, new Date().toISOString(), id);

  if (info.changes === 0) {
    return res.status(404).json({ error: "This patient no longer exists." });
  }
  res.json({ ok: true });
});

// Nurse: discharge (delete) a patient
app.delete("/api/patients/:id", need("Nurse"), (req, res) => {
  const id = Number(req.params.id);
  const info = db.prepare("DELETE FROM patients WHERE id = ?").run(id);
  if (info.changes === 0) {
    return res.status(404).json({ error: "This patient was already discharged." });
  }
  res.json({ ok: true });
});

app.listen(PORT, () => {
  console.log("ICU Monitor running on http://localhost:" + PORT);
});