ALTER TABLE sites
    ADD COLUMN last_check TIMESTAMP;

UPDATE sites s
SET last_check = c.created_at
    FROM (
    SELECT site_id, MAX(created_at) AS created_at
    FROM checks
    GROUP BY site_id
) c
WHERE s.id = c.site_id;

CREATE OR REPLACE FUNCTION update_last_check()
RETURNS TRIGGER AS $$
BEGIN
UPDATE sites
SET last_check = NEW.created_at
WHERE id = NEW.site_id;
RETURN NEW;
END;
$$ LANGUAGE plpgsql;

CREATE TRIGGER trg_update_last_check
    AFTER INSERT ON checks
    FOR EACH ROW
    EXECUTE FUNCTION update_last_check();
