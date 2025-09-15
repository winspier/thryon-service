ALTER TABLE users
    ADD COLUMN notifications_enabled BOOLEAN NOT NULL DEFAULT FALSE,
ADD COLUMN notifications_channel_id INT;