-- Testing the parser comment handling 
CREATE TABLE Test; -- This is a comment
SELECT * FROM Test;
INSERT INTO Test VALUES (1, 'Test');
SELECT * FROM Test;