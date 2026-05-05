

-- If the database doesn't exist, create it. Then switch to it.
CREATE DATABASE IF NOT EXISTS annexassessment;
USE annexassessment;

-- 2.  CLEANUP: Drop the table if it already exists 

DROP TABLE IF EXISTS STUDENT;

-- 3.  SCHEMA: Create the STUDENT table
CREATE TABLE STUDENT (
    ID INT PRIMARY KEY,
    NAME VARCHAR(100) NOT NULL,
    SCORE DECIMAL(5,2) NOT NULL
);

-- 4.      DATA: Insert sample records
INSERT INTO STUDENT (ID, NAME, SCORE) VALUES
(1, 'Bob', 50.0),
(2, 'John', 65.5),
(3, 'Harry', 45.0),
(4, 'Dick', 85.0),
(5, 'Dev', 25.0),
(6, 'Sid', 98.0),
(7, 'Tom', 90.0),
(8, 'Julia', 70.5),
(9, 'Erica', 81.0),
(10, 'Jerry', 85.0);

--                   5. QUERY: Select Top 3 Students
-- Logic: Order by Score (High to Low), then by ID (Low to High) for ties.
SELECT 
    ID, 
    NAME
FROM 
    STUDENT
ORDER BY 
    SCORE DESC,   
    ID ASC        
LIMIT 3;          


-- output
-- +----+------+
-- | ID | NAME |
-- +----+------+
-- |  6 | Sid  |
-- |  7 | Tom  |
-- |  4 | Dick |
-- +----+------+
-- 3 rows in set (0.00 sec)