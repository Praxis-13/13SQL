CREATE TABLE users (id INT, name VARCHAR, active BOOL);
SHOW TABLES;
SHOW TABLE users;
INSERT INTO users VALUES (1, 'Alice', 'true');
INSERT INTO users VALUES (2, 'Bob', 'false');
INSERT INTO users VALUES (3, 'Charlie', 'true');
SELECT * FROM users;
SELECT * FROM users WHERE id = 2;
SELECT * FROM users WHERE active = 'true';
