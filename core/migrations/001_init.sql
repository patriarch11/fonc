CREATE TABLE device (
    id BLOB NOT NULL PRIMARY KEY CHECK(length(id) = 16),
    name TEXT NOT NULL,
    public_key BLOB NOT NULL CHECK (length(public_key) = 32),
    paired_at INTEGER NOT NULL,
    revoked_at INTEGER
) STRICT;

CREATE TABLE operation_log (
    device_id BLOB NOT NULL CHECK(length(device_id) = 16),
    kind TEXT NOT NULL CHECK(kind IN ('create', 'update', 'delete')),
    entity_id BLOB NOT NULL CHECK(length(entity_id) = 16),
    entity TEXT NOT NULL,
    seq INTEGER NOT NULL,
    completed_at INTEGER NOT NULL,
    PRIMARY KEY (device_id, seq)
) STRICT, WITHOUT ROWID;

CREATE TABLE currency (
    code TEXT NOT NULL PRIMARY KEY,
    minor_units INTEGER NOT NULL CHECK(minor_units >= 0),
    icon TEXT,
    created_by BLOB CHECK(created_by IS NULL OR length(created_by) = 16),
    hlc INTEGER NOT NULL,
    created_at INTEGER NOT NULL,
    updated_at INTEGER
) STRICT;
