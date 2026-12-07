CREATE TABLE device (
  id BLOB NOT NULL PRIMARY KEY CHECK (length(id) = 16),
  name TEXT NOT NULL,
  public_key BLOB NOT NULL CHECK (length(public_key) = 32),
  paired_at INTEGER NOT NULL,
  revoked_at INTEGER
) STRICT;

CREATE TABLE oplog (
  device_id BLOB NOT NULL CHECK (length(device_id) = 16),
  seq INTEGER NOT NULL,
  hlc INTEGER NOT NULL,
  entity TEXT NOT NULL,
  entity_id BLOB NOT NULL,
  kind TEXT NOT NULL CHECK (kind IN ('create', 'update', 'delete')),
  payload BLOB,
  CHECK ((kind = 'delete') = (payload IS NULL)),
  PRIMARY KEY (device_id, seq)
) STRICT,
WITHOUT ROWID;

CREATE INDEX oplog_hlc ON oplog (hlc);

CREATE TABLE currency (
  code TEXT NOT NULL PRIMARY KEY,
  minor_units INTEGER NOT NULL CHECK (minor_units >= 0),
  icon TEXT NOT NULL,
  created_by BLOB CHECK (
    created_by IS NULL
    OR length(created_by) = 16
  ),
  hlc INTEGER NOT NULL,
  created_at INTEGER NOT NULL,
  deleted INTEGER NOT NULL DEFAULT 0 CHECK (deleted IN (0, 1))
) STRICT;

CREATE TABLE account (
  id BLOB NOT NULL PRIMARY KEY CHECK (length(id) = 16),
  currency_code TEXT NOT NULL REFERENCES currency (code),
  icon TEXT NOT NULL,
  name TEXT NOT NULL,
  created_by BLOB NOT NULL CHECK (length(created_by) = 16),
  hlc INTEGER NOT NULL,
  created_at INTEGER NOT NULL,
  deleted INTEGER NOT NULL DEFAULT 0 CHECK (deleted IN (0, 1))
) STRICT;
