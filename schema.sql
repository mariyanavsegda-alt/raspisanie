CREATE TABLE IF NOT EXISTS programs (
    id SERIAL PRIMARY KEY,
    name TEXT UNIQUE NOT NULL
);

CREATE TABLE IF NOT EXISTS groups (
    id SERIAL PRIMARY KEY,
    program_id INT REFERENCES programs(id) ON DELETE CASCADE,
    name TEXT NOT NULL,
    UNIQUE(program_id, name)
);

CREATE TABLE IF NOT EXISTS lessons (
    id SERIAL PRIMARY KEY,
    group_id INT REFERENCES groups(id) ON DELETE CASCADE,
    day TEXT NOT NULL,
    pair INT NOT NULL,
    pair_end INT NOT NULL,
    time TEXT NOT NULL,
    week TEXT NOT NULL CHECK (week IN ('both', 'odd', 'even')),
    text TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_lessons_group_day ON lessons(group_id, day);
