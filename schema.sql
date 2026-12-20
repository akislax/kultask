CREATE TABLE users (
    id INTEGER GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    login TEXT NOT NULL UNIQUE CHECK (login ~ '[^[:space:]]' AND octet_length(login) <= 255),
    password_hash TEXT NOT NULL CHECK (password_hash LIKE '$argon2id$%' AND octet_length(password_hash) <= 127)
);

CREATE FUNCTION public.kultask_valid_tags(values_to_check TEXT[]) RETURNS BOOLEAN
LANGUAGE SQL IMMUTABLE STRICT SET search_path = pg_catalog
AS $$
    SELECT NOT EXISTS (
        SELECT 1 FROM unnest(values_to_check) AS item(tag)
        WHERE tag IS NULL OR octet_length(tag) > 128 OR
            translate(tag, U&'\0009\000A\000B\000C\000D\0020\0085\00A0\1680\2000\2001\2002\2003\2004\2005\2006\2007\2008\2009\200A\2028\2029\202F\205F\3000', '') = ''
    );
$$;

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
    CONSTRAINT tasks_valid_tags_check CHECK (public.kultask_valid_tags(tags)),
    priority INTEGER NOT NULL CHECK (priority BETWEEN 1 AND 3),
    date DATE NOT NULL CHECK (date BETWEEN DATE '0001-01-01' AND DATE '9999-12-31'),
    time TIME NOT NULL CHECK (time < TIME '24:00:00' AND EXTRACT(second FROM time) = 0),
    done BOOLEAN NOT NULL DEFAULT FALSE,
    repeat INTEGER NOT NULL DEFAULT 0 CHECK (repeat BETWEEN 0 AND 4)
);

CREATE INDEX tasks_user_id_idx ON tasks (user_id);
