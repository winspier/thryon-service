
-- users
CREATE TABLE users (
       id SERIAL PRIMARY KEY,
       name TEXT NOT NULL,
       email TEXT UNIQUE NOT NULL,
       password TEXT NOT NULL,          -- bcrypt хэш
       is_active BOOLEAN NOT NULL DEFAULT TRUE,
       roles TEXT[] NOT NULL DEFAULT '{User}',
       created_at TIMESTAMP NOT NULL DEFAULT now(),
       updated_at TIMESTAMP NOT NULL DEFAULT now()
);

-- sites
CREATE TABLE sites (
       id SERIAL PRIMARY KEY,
       user_id INT REFERENCES users(id),
       name TEXT NOT NULL,
       url TEXT NOT NULL,
       check_interval_seconds INT NOT NULL DEFAULT 60,
       description TEXT,
       is_active BOOLEAN NOT NULL DEFAULT TRUE,
       created_at TIMESTAMP NOT NULL DEFAULT now(),
       updated_at TIMESTAMP NOT NULL DEFAULT now()
);

-- checks
CREATE TABLE checks (
        id SERIAL PRIMARY KEY,
        site_id INT REFERENCES sites(id),
        status TEXT NOT NULL,
        http_status INT,
        response_time_ms INT,
        details TEXT,
        error_message TEXT,
        created_at TIMESTAMP NOT NULL DEFAULT now()
);