CREATE TABLE users (
    id INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    login TEXT NOT NULL UNIQUE CHECK (login ~ '[^[:space:]]' AND octet_length(login) <= 255),
    password_hash TEXT NOT NULL CHECK (password_hash LIKE '$argon2id$%' AND octet_length(password_hash) <= 127)
);

CREATE TABLE tasks (
    id INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    title TEXT NOT NULL CHECK (title ~ '[^[:space:]]' AND octet_length(title) <= 512),
    description TEXT NOT NULL DEFAULT '' CHECK (octet_length(description) <= 4096),
    category TEXT NOT NULL CHECK (category ~ '[^[:space:]]' AND octet_length(category) <= 256),
    tags TEXT[] NOT NULL DEFAULT '{}' CHECK (
        cardinality(tags) <= 32 AND
        (array_ndims(tags) IS NULL OR (array_ndims(tags) = 1 AND array_lower(tags, 1) = 1)) AND
        array_position(tags, NULL) IS NULL
    ),
    priority INTEGER NOT NULL CHECK (priority BETWEEN 1 AND 3),
    date DATE NOT NULL CHECK (date BETWEEN DATE '0001-01-01' AND DATE '9999-12-31'),
    time TIME NOT NULL CHECK (time < TIME '24:00:00' AND EXTRACT(second FROM time) = 0),
    done BOOLEAN NOT NULL DEFAULT FALSE,
    repeat INTEGER NOT NULL DEFAULT 0 CHECK (repeat BETWEEN 0 AND 4)
);
