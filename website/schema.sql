-- npx wrangler d1 execute busanzeige --remote --file schema.sql
CREATE TABLE IF NOT EXISTS subscribers (
  email TEXT PRIMARY KEY,
  token TEXT NOT NULL UNIQUE,
  confirmed INTEGER NOT NULL DEFAULT 0,
  created INTEGER NOT NULL,
  mailed INTEGER NOT NULL  -- last confirmation mail, at most one a day per address
);
CREATE TABLE IF NOT EXISTS notified (version TEXT PRIMARY KEY, at INTEGER NOT NULL);  -- a release is mailed once
