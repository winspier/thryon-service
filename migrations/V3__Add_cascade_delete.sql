ALTER TABLE checks
DROP CONSTRAINT IF EXISTS checks_site_id_fkey;

ALTER TABLE checks
    ADD CONSTRAINT checks_site_id_fkey
        FOREIGN KEY (site_id)
            REFERENCES sites(id)
            ON DELETE CASCADE;

ALTER TABLE sites
DROP CONSTRAINT IF EXISTS sites_user_id_fkey;

ALTER TABLE sites
    ADD CONSTRAINT sites_user_id_fkey
        FOREIGN KEY (user_id)
            REFERENCES users(id)
            ON DELETE CASCADE;
