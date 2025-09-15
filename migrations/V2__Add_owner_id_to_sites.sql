ALTER TABLE sites
    ADD COLUMN owner_id INT NOT NULL DEFAULT 1;

ALTER TABLE sites
    ADD CONSTRAINT fk_sites_owner
        FOREIGN KEY (owner_id)
            REFERENCES users(id)
            ON DELETE CASCADE;
