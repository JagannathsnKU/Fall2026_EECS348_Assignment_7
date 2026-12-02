/*
 * ============================================================================
 * Program Name:   EECS 348 Assignment 7 - University MySQL Database Manager
 * Description:    Object-oriented C++ program using MySQL Connector/C++ that
 *                 drops and recreates five relational tables (Course7,
 *                 Faculty7, Student7, Offering7, and Enrollment7) with
 *                 referential integrity constraints, populates them with the
 *                 provided university dataset, and executes 12 SQL queries
 *                 formatted as ASCII tables.
 * Inputs:         MySQL server credentials (defaulting to the KU EECS MySQL
 *                 host tcp://mysql.eecs.ku.edu:3306 and schema 348f26_j339s372,
 *                 or passed via command-line arguments: host, username,
 *                 password, database) and embedded SQL schema/seed statements
 *                 from Assignment7SQLTables.zip.
 * Outputs:        Formatted console output displaying each query number, the
 *                 exact prompt query description, and the resulting rows in an
 *                 aligned ASCII table with row counts.
 * Collaborators:  None (individual assignment).
 * Other Sources:  1. Claude (Claude 3.5 Sonnet, https://claude.ai) - provided
 *                    the baseline object-oriented C++ class structure and
 *                    initial SQL query definitions.
 *                 2. Gemini (https://gemini.google.com) - used as the second
 *                    GenAI comparison model during evaluation.
 * Author:         Jagannath Sritinath Nair
 * Creation Date:  December 1, 2026
 * ============================================================================
 */

#include <mysql_driver.h> // Include MySQL Connector/C++ driver header to obtain driver instances
#include <mysql_connection.h> // Include MySQL Connector/C++ connection header for database sessions
#include <cppconn/statement.h> // Include statement header to execute DDL, DML, and SELECT queries
#include <cppconn/resultset.h> // Include resultset header to iterate through rows returned by SELECTs
#include <cppconn/resultset_metadata.h> // Include metadata header to read column names and counts
#include <cppconn/exception.h> // Include exception header to catch and diagnose MySQL-specific errors

#include <algorithm> // Include algorithm for std::max when computing table column widths
#include <iomanip> // Include iomanip for std::setw and std::left to align table columns
#include <iostream> // Include iostream for console output via std::cout and std::cerr
#include <memory> // Include memory for std::unique_ptr RAII management of SQL objects
#include <string> // Include string for storing SQL commands, labels, and connection settings
#include <vector> // Include vector for storing table rows, column widths, and Query objects

// ============================================================================
// Class: DatabaseConnection
// Source: Baseline class structure by Claude (https://claude.ai); comments
//         and const-reference refinements by Jagannath Sritinath Nair.
// Purpose: Encapsulates the active MySQL database connection using RAII and
//          provides helper methods to run non-query statements and SELECTs.
// ============================================================================
class DatabaseConnection { // Begin definition of the DatabaseConnection wrapper class
public: // Begin public interface section accessible to external callers
    DatabaseConnection(const std::string& host, const std::string& user, // Constructor declaration taking host and username by const reference
                       const std::string& password, const std::string& schema) { // Constructor parameter continuation taking password and schema, opening body
        sql::mysql::MySQL_Driver* driver = sql::mysql::get_mysql_driver_instance(); // Retrieve singleton MySQL driver instance from Connector/C++
        conn_.reset(driver->connect(host, user, password)); // Open TCP connection to MySQL server and store ownership in conn_
        conn_->setSchema(schema); // Select the active target database schema on the connected server
    } // End of DatabaseConnection constructor body

    void execute(const std::string& sql) { // Declare method to run DDL/DML SQL statements that do not return a result set
        std::unique_ptr<sql::Statement> stmt(conn_->createStatement()); // Create a scoped SQL Statement object managed by unique_ptr
        stmt->execute(sql); // Execute the provided SQL statement string on the database
    } // End of execute method body

    std::unique_ptr<sql::ResultSet> query(const std::string& sql) { // Declare method to run a SELECT query and return a smart pointer to ResultSet
        std::unique_ptr<sql::Statement> stmt(conn_->createStatement()); // Create a scoped SQL Statement object for running the SELECT query
        return std::unique_ptr<sql::ResultSet>(stmt->executeQuery(sql)); // Run executeQuery and wrap the returned ResultSet pointer in unique_ptr
    } // End of query method body

private: // Begin private data member section encapsulated inside DatabaseConnection
    std::unique_ptr<sql::Connection> conn_; // Smart pointer owning the active MySQL connection handle
}; // End of DatabaseConnection class definition

// ============================================================================
// Class: TablePrinter
// Source: Baseline table-formatting logic by Claude (https://claude.ai);
//         line-by-line comments by Jagannath Sritinath Nair.
// Purpose: Reads ResultSet metadata and rows to render dynamically sized
//          ASCII tables with column headers, borders, and total row counts.
// ============================================================================
class TablePrinter { // Begin definition of the TablePrinter utility class
public: // Begin public interface section for printing SQL result sets
    static void print(sql::ResultSet& rs) { // Static method accepting a ResultSet reference and printing it as an ASCII table
        sql::ResultSetMetaData* meta = rs.getMetaData(); // Retrieve metadata object describing columns of the ResultSet
        const unsigned int cols = meta->getColumnCount(); // Store the total number of columns in the result set

        std::vector<std::string> headers; // Declare vector to store column header labels
        std::vector<size_t> widths; // Declare vector to track the maximum character width of each column
        for (unsigned int i = 1; i <= cols; ++i) { // Loop through 1-based column indices from 1 to cols
            headers.push_back(meta->getColumnLabel(i)); // Fetch column label/alias and append it to headers vector
            widths.push_back(headers.back().size()); // Initialize this column's display width to the length of its header
        } // End of column header initialization loop

        std::vector<std::vector<std::string>> rows; // Declare 2D vector to buffer all rows before printing
        while (rs.next()) { // Advance cursor through every row in the ResultSet until none remain
            std::vector<std::string> row; // Declare temporary vector to hold string values for the current row
            for (unsigned int i = 1; i <= cols; ++i) { // Iterate across each column in the current row
                std::string v = rs.isNull(i) ? "NULL" : std::string(rs.getString(i)); // Convert NULL fields to "NULL" or read field value as std::string
                widths[i - 1] = std::max(widths[i - 1], v.size()); // Update column width if this cell's string is longer than current max
                row.push_back(v); // Append the formatted cell value to the current row vector
            } // End of inner column-extraction loop
            rows.push_back(row); // Append the completed row vector into the rows buffer
        } // End of ResultSet row-iteration while loop

        printSeparator(widths); // Print the top horizontal border line of the ASCII table
        printRow(headers, widths); // Print the formatted column header row
        printSeparator(widths); // Print the divider line between headers and data rows
        for (const auto& r : rows) { // Iterate through each buffered data row in rows
            printRow(r, widths); // Print the current data row aligned to the computed column widths
        } // End of data-row printing loop
        printSeparator(widths); // Print the bottom horizontal border line of the ASCII table
        std::cout << rows.size() << " row(s)\n\n"; // Print the total count of returned rows followed by a blank line
    } // End of TablePrinter::print method body

private: // Begin private helper methods used internally by TablePrinter
    static void printSeparator(const std::vector<size_t>& w) { // Static helper to print a horizontal border line matching column widths
        std::cout << '+'; // Output the starting '+' corner character of the border
        for (size_t x : w) { // Loop over each column width value in vector w
            std::cout << std::string(x + 2, '-') << '+'; // Output (width + 2) dashes for cell padding followed by a '+' junction
        } // End of separator column loop
        std::cout << '\n'; // Output a newline character to finish the border line
    } // End of printSeparator method body

    static void printRow(const std::vector<std::string>& r, const std::vector<size_t>& w) { // Static helper to print one pipe-delimited row
        std::cout << '|'; // Output the left-most '|' border of the table row
        for (size_t i = 0; i < r.size(); ++i) { // Loop through each cell index i in the row vector
            std::cout << ' ' << std::left << std::setw(static_cast<int>(w[i])) << r[i] << " |"; // Print cell value left-padded to width w[i] and closing '|'
        } // End of cell-printing loop
        std::cout << '\n'; // Output a newline character to finish the table row
    } // End of printRow method body
}; // End of TablePrinter class definition

// ============================================================================
// Class: SchemaBuilder
// Source: Baseline multi-row schema setup by Claude (https://claude.ai);
//         modified by Jagannath Sritinath Nair to enforce FOREIGN KEY
//         constraints across Offering7 and Enrollment7 in dependency order.
// Purpose: Drops any prior Assignment 7 tables, creates all five tables with
//          primary and foreign keys, and batch-inserts the initial dataset.
// ============================================================================
class SchemaBuilder { // Begin definition of the SchemaBuilder class
public: // Begin public interface section for building and populating tables
    explicit SchemaBuilder(DatabaseConnection& db) : db_(db) {} // Explicit constructor binding db_ reference to active DatabaseConnection

    void build() { // Public orchestrator method to reset tables, create schemas, and insert seed rows
        dropTables(); // Drop existing Assignment 7 tables in reverse foreign-key dependency order
        createTables(); // Create all five Assignment 7 tables with primary and foreign keys
        populateCourse(); // Insert initial course catalog records into Course7
        populateFaculty(); // Insert initial professor records into Faculty7
        populateStudent(); // Insert initial student records into Student7
        populateOffering(); // Insert initial course section offerings into Offering7
        populateEnrollment(); // Insert initial student course enrollments into Enrollment7
    } // End of build method body

private: // Begin private helper methods and member data for SchemaBuilder
    DatabaseConnection& db_; // Reference to the DatabaseConnection used to execute SQL statements

    void dropTables() { // Drops child tables before parent tables so foreign-key checks never fail
        db_.execute("DROP TABLE IF EXISTS Enrollment7"); // Drop Enrollment7 first because it references Offering7 and Student7
        db_.execute("DROP TABLE IF EXISTS Offering7"); // Drop Offering7 second because it references Course7 and Faculty7
        db_.execute("DROP TABLE IF EXISTS Student7"); // Drop Student7 parent table if it already exists
        db_.execute("DROP TABLE IF EXISTS Faculty7"); // Drop Faculty7 parent table if it already exists
        db_.execute("DROP TABLE IF EXISTS Course7"); // Drop Course7 parent table if it already exists
    } // End of dropTables method body

    void createTables() { // Creates the five relational tables with primary keys and foreign key constraints
        db_.execute( // Execute CREATE TABLE statement for Course7
            "CREATE TABLE Course7 (" // Begin Course7 table definition
            " CourseNo CHAR(6) PRIMARY KEY," // Define CourseNo as 6-character primary key
            " CrsDesc VARCHAR(50)," // Define CrsDesc for course title up to 50 characters
            " CrsUnits INTEGER)"); // Define CrsUnits as integer credit hours and close statement

        db_.execute( // Execute CREATE TABLE statement for Faculty7
            "CREATE TABLE Faculty7 (" // Begin Faculty7 table definition
            " FacNo CHAR(11) PRIMARY KEY," // Define FacNo as 11-character SSN-style primary key
            " FacFirstName VARCHAR(30)," // Define FacFirstName up to 30 characters
            " FacLastName VARCHAR(30)," // Define FacLastName up to 30 characters
            " FacCity VARCHAR(30)," // Define FacCity for faculty city of residence
            " FacState CHAR(2)," // Define FacState as 2-letter state abbreviation
            " FacDept CHAR(10)," // Define FacDept for academic department code
            " FacRank CHAR(4)," // Define FacRank for academic rank (PROF, ASSC, ASST)
            " FacSalary DECIMAL(10,2)," // Define FacSalary with 2 decimal places for salary
            " FacSupervisor CHAR(11)," // Define FacSupervisor storing supervisor's FacNo (nullable)
            " FacHireDate DATE," // Define FacHireDate storing hire date in YYYY-MM-DD format
            " FacZipCode CHAR(10))"); // Define FacZipCode storing ZIP+4 code and close statement

        db_.execute( // Execute CREATE TABLE statement for Student7
            "CREATE TABLE Student7 (" // Begin Student7 table definition
            " StdNo CHAR(11) PRIMARY KEY," // Define StdNo as 11-character primary key
            " StdFirstName VARCHAR(50)," // Define StdFirstName up to 50 characters
            " StdLastName VARCHAR(50)," // Define StdLastName up to 50 characters
            " StdCity VARCHAR(50)," // Define StdCity for student city of residence
            " StdState CHAR(2)," // Define StdState as 2-letter state abbreviation
            " StdZip CHAR(10)," // Define StdZip storing student ZIP+4 code
            " StdMajor CHAR(6)," // Define StdMajor storing major code (e.g., IS, FIN, ACCT)
            " StdClass CHAR(6)," // Define StdClass storing class standing (FR, SO, JR, SR)
            " StdGPA DECIMAL(3,2) DEFAULT 0)"); // Define StdGPA defaulting to 0.00 and close statement

        db_.execute( // Execute CREATE TABLE statement for Offering7
            "CREATE TABLE Offering7 (" // Begin Offering7 table definition
            " OfferNo INTEGER PRIMARY KEY," // Define OfferNo as integer primary key
            " CourseNo CHAR(6)," // Define CourseNo foreign key referencing Course7
            " OffTerm CHAR(6)," // Define OffTerm storing academic term (FALL, WINTER, SPRING, SUMMER)
            " OffYear INTEGER," // Define OffYear storing 4-digit calendar year
            " OffLocation VARCHAR(30)," // Define OffLocation storing building and room number
            " OffTime VARCHAR(10)," // Define OffTime storing class start time
            " FacNo CHAR(11)," // Define FacNo foreign key referencing assigned instructor in Faculty7
            " OffDays CHAR(6) DEFAULT 'MW'," // Define OffDays defaulting to 'MW' meeting pattern
            " FOREIGN KEY (CourseNo) REFERENCES Course7(CourseNo)," // Enforce referential integrity from Offering7.CourseNo to Course7
            " FOREIGN KEY (FacNo) REFERENCES Faculty7(FacNo))"); // Enforce referential integrity from Offering7.FacNo to Faculty7

        db_.execute( // Execute CREATE TABLE statement for Enrollment7
            "CREATE TABLE Enrollment7 (" // Begin Enrollment7 associative table definition
            " OfferNo INTEGER," // Define OfferNo part of composite primary key and FK to Offering7
            " StdNo CHAR(11)," // Define StdNo part of composite primary key and FK to Student7
            " EnrGrade DECIMAL(3,2)," // Define EnrGrade storing student's numeric grade in the offering
            " PRIMARY KEY (OfferNo, StdNo)," // Define composite primary key on (OfferNo, StdNo)
            " FOREIGN KEY (OfferNo) REFERENCES Offering7(OfferNo)," // Enforce foreign key reference to Offering7(OfferNo)
            " FOREIGN KEY (StdNo) REFERENCES Student7(StdNo))"); // Enforce foreign key reference to Student7(StdNo)
    } // End of createTables method body

    void populateCourse() { // Batch-inserts all 7 initial course records into Course7
        db_.execute( // Execute multi-row INSERT statement for Course7
            "INSERT INTO Course7 (CourseNo, CrsDesc, CrsUnits) VALUES " // Specify target columns in Course7
            "('FIN300', 'FUNDAMENTALS OF FINANCE', 4)," // Row 1: FIN300 course record
            "('FIN450', 'PRINCIPLES OF INVESTMENTS', 4)," // Row 2: FIN450 course record
            "('FIN480', 'CORPORATE FINANCE', 4)," // Row 3: FIN480 course record
            "('IS320', 'FUNDAMENTALS OF BUSINESS PROGRAMMING', 4)," // Row 4: IS320 course record
            "('IS460', 'SYSTEMS ANALYSIS', 4)," // Row 5: IS460 course record
            "('IS470', 'BUSINESS DATA COMMUNICATIONS', 4)," // Row 6: IS470 course record
            "('IS480', 'FUNDAMENTALS OF DATABASE MANAGEMENT', 4)"); // Row 7: IS480 course record and close statement
    } // End of populateCourse method body

    void populateFaculty() { // Batch-inserts all 6 initial faculty records into Faculty7
        db_.execute( // Execute multi-row INSERT statement for Faculty7
            "INSERT INTO Faculty7 (FacNo, FacFirstName, FacLastName, FacCity, FacState, " // First half of target column list for Faculty7
            "FacDept, FacRank, FacSalary, FacSupervisor, FacHireDate, FacZipCode) VALUES " // Second half of target column list for Faculty7
            "('543-21-0987', 'VICTORIA', 'EMMANUEL', 'BOTHELL', 'WA', 'MS', 'PROF', 120000.00, NULL, '2008-04-15', '98011-2242')," // Row 1: Victoria Emmanuel
            "('765-43-2109', 'NICKI', 'MACON', 'BELLEVUE', 'WA', 'FIN', 'PROF', 65000.00, NULL, '2009-04-11', '98015-9945')," // Row 2: Nicki Macon
            "('654-32-1098', 'LEONARD', 'FIBON', 'SEATTLE', 'WA', 'MS', 'ASSC', 70000.00, '543-21-0987', '2006-05-01', '98121-0094')," // Row 3: Leonard Fibon
            "('098-76-5432', 'LEONARD', 'VINCE', 'SEATTLE', 'WA', 'MS', 'ASST', 35000.00, '654-32-1098', '2007-04-10', '98111-9921')," // Row 4: Leonard Vince
            "('876-54-3210', 'CRISTOPHER', 'COLAN', 'SEATTLE', 'WA', 'MS', 'ASST', 40000.00, '654-32-1098', '2011-03-01', '98114-1332')," // Row 5: Cristopher Colan
            "('987-65-4321', 'JULIA', 'MILLS', 'SEATTLE', 'WA', 'FIN', 'ASSC', 75000.00, '765-43-2109', '2012-03-15', '98114-9954')"); // Row 6: Julia Mills and close statement
    } // End of populateFaculty method body

    void populateStudent() { // Batch-inserts all 11 initial student records into Student7
        db_.execute( // Execute multi-row INSERT statement for Student7
            "INSERT INTO Student7 (StdNo, StdFirstName, StdLastName, StdCity, StdState, " // First half of target column list for Student7
            "StdMajor, StdClass, StdGPA, StdZip) VALUES " // Second half matching exact INSERT order from student.SQL
            "('123-45-6789', 'HOMER', 'WELLS', 'SEATTLE', 'WA', 'IS', 'FR', 3.00, '98121-1111')," // Row 1: Homer Wells
            "('124-56-7890', 'BOB', 'NORBERT', 'BOTHELL', 'WA', 'FIN', 'JR', 2.70, '98011-2121')," // Row 2: Bob Norbert
            "('234-56-7890', 'CANDY', 'KENDALL', 'TACOMA', 'WA', 'ACCT', 'JR', 3.50, '99042-3321')," // Row 3: Candy Kendall
            "('345-67-8901', 'WALLY', 'KENDALL', 'SEATTLE', 'WA', 'IS', 'SR', 2.80, '98123-1141')," // Row 4: Wally Kendall
            "('456-78-9012', 'JOE', 'ESTRADA', 'SEATTLE', 'WA', 'FIN', 'SR', 3.20, '98121-2333')," // Row 5: Joe Estrada
            "('567-89-0123', 'MARIAH', 'DODGE', 'SEATTLE', 'WA', 'IS', 'JR', 3.60, '98114-0021')," // Row 6: Mariah Dodge
            "('678-90-1234', 'TESS', 'DODGE', 'REDMOND', 'WA', 'ACCT', 'SO', 3.30, '98116-2344')," // Row 7: Tess Dodge
            "('789-01-2345', 'ROBERTO', 'MORALES', 'SEATTLE', 'WA', 'FIN', 'JR', 2.50, '98121-2212')," // Row 8: Roberto Morales
            "('876-54-3210', 'CRISTOPHER', 'COLAN', 'SEATTLE', 'WA', 'IS', 'SR', 4.00, '98114-1332')," // Row 9: Cristopher Colan
            "('890-12-3456', 'LUKE', 'BRAZZI', 'SEATTLE', 'WA', 'IS', 'SR', 2.20, '98116-0021')," // Row 10: Luke Brazzi
            "('901-23-4567', 'WILLIAM', 'PILGRIM', 'BOTHELL', 'WA', 'IS', 'SO', 3.80, '98113-1885')"); // Row 11: William Pilgrim and close statement
    } // End of populateStudent method body

    void populateOffering() { // Batch-inserts all 13 course offering records into Offering7
        db_.execute( // Execute multi-row INSERT statement for Offering7
            "INSERT INTO Offering7 (OfferNo, CourseNo, OffTerm, OffYear, OffLocation, " // First half of target column list for Offering7
            "OffTime, FacNo, OffDays) VALUES " // Second half of target column list for Offering7
            "(1111, 'IS320', 'SUMMER', 2020, 'BLM302', '10:30:00', NULL, 'MW')," // Row 1: Offering 1111
            "(1234, 'IS320', 'FALL', 2019, 'BLM302', '10:30:00', '098-76-5432', 'MW')," // Row 2: Offering 1234
            "(2222, 'IS460', 'SUMMER', 2019, 'BLM412', '13:30:00', NULL, 'TTH')," // Row 3: Offering 2222
            "(3333, 'IS320', 'SPRING', 2020, 'BLM214', '08:30:00', '098-76-5432', 'MW')," // Row 4: Offering 3333
            "(4321, 'IS320', 'FALL', 2019, 'BLM214', '15:30:00', '098-76-5432', 'TTH')," // Row 5: Offering 4321
            "(4444, 'IS320', 'WINTER', 2020, 'BLM302', '15:30:00', '543-21-0987', 'TTH')," // Row 6: Offering 4444
            "(5555, 'FIN300', 'WINTER', 2020, 'BLM207', '08:30:00', '765-43-2109', 'MW')," // Row 7: Offering 5555
            "(5678, 'IS480', 'WINTER', 2020, 'BLM302', '10:30:00', '987-65-4321', 'MW')," // Row 8: Offering 5678
            "(5679, 'IS480', 'SPRING', 2020, 'BLM412', '15:30:00', '876-54-3210', 'TTH')," // Row 9: Offering 5679
            "(6666, 'FIN450', 'WINTER', 2020, 'BLM212', '10:30:00', '987-65-4321', 'TTH')," // Row 10: Offering 6666
            "(7777, 'FIN480', 'SPRING', 2020, 'BLM305', '13:30:00', '765-43-2109', 'MW')," // Row 11: Offering 7777
            "(8888, 'IS320', 'SUMMER', 2020, 'BLM405', '13:30:00', '654-32-1098', 'MW')," // Row 12: Offering 8888
            "(9876, 'IS460', 'SPRING', 2020, 'BLM307', '13:30:00', '654-32-1098', 'TTH')"); // Row 13: Offering 9876 and close statement
    } // End of populateOffering method body

    void populateEnrollment() { // Batch-inserts all 38 student enrollment records into Enrollment7
        db_.execute( // Execute multi-row INSERT statement for Enrollment7
            "INSERT INTO Enrollment7 (OfferNo, StdNo, EnrGrade) VALUES " // Specify target columns in Enrollment7
            "(1234, '123-45-6789', 3.30), (1234, '234-56-7890', 3.50), (1234, '345-67-8901', 3.20)," // Enrollments 1-3 in Offering 1234
            "(1234, '456-78-9012', 3.10), (1234, '567-89-0123', 3.80), (1234, '678-90-1234', 3.40)," // Enrollments 4-6 in Offering 1234
            "(4321, '123-45-6789', 3.50), (4321, '124-56-7890', 3.20), (4321, '789-01-2345', 3.50)," // Enrollments 1-3 in Offering 4321
            "(4321, '876-54-3210', 3.10), (4321, '890-12-3456', 3.40), (4321, '901-23-4567', 3.10)," // Enrollments 4-6 in Offering 4321
            "(5555, '123-45-6789', 3.20), (5555, '124-56-7890', 2.70)," // Enrollments 1-2 in Offering 5555
            "(5678, '123-45-6789', 3.20), (5678, '234-56-7890', 2.80), (5678, '345-67-8901', 3.30)," // Enrollments 1-3 in Offering 5678
            "(5678, '456-78-9012', 3.40), (5678, '567-89-0123', 2.60)," // Enrollments 4-5 in Offering 5678
            "(5679, '123-45-6789', 2.00), (5679, '124-56-7890', 3.70), (5679, '678-90-1234', 3.30)," // Enrollments 1-3 in Offering 5679
            "(5679, '789-01-2345', 3.80), (5679, '890-12-3456', 2.90), (5679, '901-23-4567', 3.10)," // Enrollments 4-6 in Offering 5679
            "(6666, '234-56-7890', 3.10), (6666, '567-89-0123', 3.60)," // Enrollments 1-2 in Offering 6666
            "(7777, '876-54-3210', 3.40), (7777, '890-12-3456', 3.70), (7777, '901-23-4567', 3.40)," // Enrollments 1-3 in Offering 7777
            "(9876, '124-56-7890', 3.50), (9876, '234-56-7890', 3.20), (9876, '345-67-8901', 3.20)," // Enrollments 1-3 in Offering 9876
            "(9876, '456-78-9012', 3.40), (9876, '567-89-0123', 2.60), (9876, '678-90-1234', 3.30)," // Enrollments 4-6 in Offering 9876
            "(9876, '901-23-4567', 4.00)," // Enrollment 7 in Offering 9876
            "(1111, '901-23-4567', 0.00)"); // Enrollment 1 in Offering 1111 and close statement
    } // End of populateEnrollment method body
}; // End of SchemaBuilder class definition

// ============================================================================
// Class: Query
// Source: Baseline Query encapsulation by Claude (https://claude.ai);
//         modified by Jagannath Sritinath Nair to pass strings by const
//         reference and format headers to match the assignment specification.
// Purpose: Represents an individual numbered assignment task containing its
//          prompt description, optional DML pre-statements, and SELECT query.
// ============================================================================
class Query { // Begin definition of the Query encapsulation class
public: // Begin public interface section for Query objects
    Query(int number, const std::string& description, const std::string& selectSql, // Constructor taking query number, description, and SELECT SQL
          const std::vector<std::string>& preStatements = {}) // Optional vector of DML statements executed prior to SELECT
        : number_(number), description_(description), // Member initializer list for query number and prompt description
          selectSql_(selectSql), pre_(preStatements) {} // Member initializer list for SELECT SQL and pre-statements, empty body

    void run(DatabaseConnection& db) const { // Executes prerequisite DML statements, runs the SELECT, and prints results
        std::cout << number_ << ". " << description_ << "\n"; // Display query number and exact prompt description before results
        for (const auto& stmt : pre_) { // Iterate through any prerequisite INSERT or UPDATE statements
            db.execute(stmt); // Execute each prerequisite DML statement against the database
        } // End of prerequisite DML execution loop
        std::unique_ptr<sql::ResultSet> rs = db.query(selectSql_); // Execute the SELECT query and capture the resulting ResultSet
        TablePrinter::print(*rs); // Print the returned rows in an aligned ASCII table
    } // End of Query::run method body

private: // Begin private data members encapsulated inside Query
    int number_; // Sequential query number (1 through 12)
    std::string description_; // Exact description of the query from the assignment instructions
    std::string selectSql_; // SQL SELECT query string whose output is displayed in table format
    std::vector<std::string> pre_; // Optional list of INSERT or UPDATE statements executed before SELECT
}; // End of Query class definition

// ============================================================================
// Class: QueryRunner
// Source: Baseline query definitions by Claude (https://claude.ai); refined by
//         Jagannath Sritinath Nair to match exact assignment prompt wording.
// Purpose: Stores all 12 assignment queries in sequential order and executes
//          them against the connected database.
// ============================================================================
class QueryRunner { // Begin definition of the QueryRunner orchestration class
public: // Begin public interface section for QueryRunner
    explicit QueryRunner(DatabaseConnection& db) : db_(db) { // Constructor storing database reference and initializing queries
        defineQueries(); // Populate the queries_ vector with all 12 assignment queries
    } // End of QueryRunner constructor body

    void runAll() const { // Public method to execute all 12 stored queries in order
        for (const auto& q : queries_) { // Loop through every Query object in the queries_ vector
            q.run(db_); // Execute the current query and print its formatted output table
        } // End of query execution loop
    } // End of runAll method body

private: // Begin private helper method and member variables for QueryRunner
    DatabaseConnection& db_; // Reference to the active DatabaseConnection wrapper
    std::vector<Query> queries_; // Ordered container storing all 12 Query objects

    void defineQueries() { // Registers each of the 12 required SQL queries with its exact prompt description
        queries_.emplace_back(1, // Add Query 1 to the queries_ vector
            "Retrieve all student information for those whose major is 'IS' from the Student7 table.", // Query 1 prompt description
            "SELECT * FROM Student7 WHERE StdMajor = 'IS'"); // Query 1 SQL selecting all columns where major is 'IS'

        queries_.emplace_back(2, // Add Query 2 to the queries_ vector
            "Retrieve the student numbers (StdNo) of students who have enrolled in more than two courses from the Enrollment7 table.", // Query 2 prompt description
            "SELECT StdNo FROM Enrollment7 GROUP BY StdNo HAVING COUNT(*) > 2"); // Query 2 SQL grouping by StdNo with count > 2

        queries_.emplace_back(3, // Add Query 3 to the queries_ vector
            "List the first and last names of all professors from the Faculty7 table who have been employed for more than 15 years as of 2025, including those hired in 2010 or earlier.", // Query 3 prompt description
            "SELECT FacFirstName, FacLastName FROM Faculty7 WHERE YEAR(FacHireDate) <= 2010"); // Query 3 SQL filtering faculty hired in 2010 or earlier

        queries_.emplace_back(4, // Add Query 4 to the queries_ vector
            "Retrieve all course numbers from the Offering7 table that were offered in Summer 2020.", // Query 4 prompt description
            "SELECT DISTINCT CourseNo FROM Offering7 WHERE OffTerm = 'SUMMER' AND OffYear = 2020"); // Query 4 SQL selecting Summer 2020 courses

        queries_.emplace_back(5, // Add Query 5 to the queries_ vector
            "List the first and last names of all professors from the Faculty7 table who live in Zip code 98114.", // Query 5 prompt description
            "SELECT FacFirstName, FacLastName FROM Faculty7 WHERE FacZipCode LIKE '98114%'"); // Query 5 SQL matching ZIP+4 prefix '98114%'

        queries_.emplace_back(6, // Add Query 6 to the queries_ vector
            "Retrieve the second-highest GPA from the Student7 table.", // Query 6 prompt description
            "SELECT MAX(StdGPA) AS SecondHighestGPA FROM Student7 " // Query 6 outer SELECT finding max GPA below overall max
            "WHERE StdGPA < (SELECT MAX(StdGPA) FROM Student7)"); // Query 6 subquery excluding the highest GPA

        queries_.emplace_back(7, // Add Query 7 to the queries_ vector
            "Retrieve the first and last names of individuals who appear in both the Student7 and Faculty7 tables.", // Query 7 prompt description
            "SELECT DISTINCT s.StdFirstName AS FirstName, s.StdLastName AS LastName " // Query 7 SELECT projecting matching first and last names
            "FROM Student7 s INNER JOIN Faculty7 f " // Query 7 INNER JOIN combining Student7 and Faculty7
            "ON s.StdFirstName = f.FacFirstName AND s.StdLastName = f.FacLastName"); // Query 7 join predicate matching first and last names

        queries_.emplace_back(8, // Add Query 8 to the queries_ vector
            "Retrieve the student number (StdNo), first and last names, and the number of selected courses from the Student7 and Enrollment7 tables.", // Query 8 prompt description
            "SELECT s.StdNo, s.StdFirstName, s.StdLastName, COUNT(e.OfferNo) AS NumCourses " // Query 8 SELECT projecting student fields and course count
            "FROM Student7 s LEFT JOIN Enrollment7 e ON s.StdNo = e.StdNo " // Query 8 LEFT JOIN preserving students even with zero enrollments
            "GROUP BY s.StdNo, s.StdFirstName, s.StdLastName ORDER BY s.StdNo"); // Query 8 GROUP BY student attributes and ORDER BY StdNo

        queries_.emplace_back(9, // Add Query 9 to the queries_ vector
            "Retrieve the first and last names of professors, along with their salaries, for the top three highest-paid professors from the Faculty7 table.", // Query 9 prompt description
            "SELECT FacFirstName, FacLastName, FacSalary FROM Faculty7 " // Query 9 SELECT projecting professor name and salary
            "ORDER BY FacSalary DESC LIMIT 3"); // Query 9 sorting descending by salary and limiting to top 3 rows

        queries_.emplace_back(10, // Add Query 10 to the queries_ vector
            "Insert a junior CS student named ALICE SMITH from TOPEKA, KS, Zip 66610-1234, with student number 888-88-8888 and a GPA of 3.85 into the Student7 table. Then display the updated table using SELECT * FROM Student7.", // Query 10 prompt description
            "SELECT * FROM Student7", // Query 10 display query showing updated Student7 table
            std::vector<std::string>{ // Query 10 prerequisite DML vector containing the INSERT statement
                "INSERT INTO Student7 (StdNo, StdFirstName, StdLastName, StdCity, StdState, " // First half of INSERT column list for Alice Smith
                "StdMajor, StdClass, StdGPA, StdZip) VALUES " // Second half of INSERT column list
                "('888-88-8888', 'ALICE', 'SMITH', 'TOPEKA', 'KS', 'CS', 'JR', 3.85, '66610-1234')"}); // Values for new junior CS student Alice Smith

        queries_.emplace_back(11, // Add Query 11 to the queries_ vector
            "Retrieve all student information from the Student7 table for students who do not have any enrollment records in the Enrollment7 table.", // Query 11 prompt description
            "SELECT * FROM Student7 s WHERE NOT EXISTS " // Query 11 outer SELECT filtering students with no enrollment rows
            "(SELECT 1 FROM Enrollment7 e WHERE e.StdNo = s.StdNo)"); // Query 11 correlated subquery checking Enrollment7 by StdNo

        queries_.emplace_back(12, // Add Query 12 to the queries_ vector
            "Student BOB NORBERT has moved to Overland Park, Kansas (KS). Update the StdCity and StdZip fields in the Student7 table to reflect this change, and then display the updated table using SELECT * FROM Student7.", // Query 12 prompt description
            "SELECT * FROM Student7", // Query 12 display query showing updated Student7 table
            std::vector<std::string>{ // Query 12 prerequisite DML vector containing the UPDATE statement
                "UPDATE Student7 SET StdCity = 'OVERLAND PARK', StdState = 'KS', StdZip = '66210-0000' " // UPDATE Bob Norbert's city, state, and zip
                "WHERE StdFirstName = 'BOB' AND StdLastName = 'NORBERT'"}); // WHERE filter targeting student Bob Norbert
    } // End of defineQueries method body
}; // End of QueryRunner class definition

// ============================================================================
// Class: Application
// Source: Baseline application wrapper by Claude (https://claude.ai);
//         comments and const-reference constructor by Jagannath Sritinath Nair.
// Purpose: Coordinates database connection setup, schema creation, query
//          execution, and top-level exception handling.
// ============================================================================
class Application { // Begin definition of the top-level Application controller class
public: // Begin public interface section for Application
    Application(const std::string& host, const std::string& user, // Constructor taking host and user strings by const reference
                const std::string& pass, const std::string& schema) // Constructor continuation taking password and schema strings
        : host_(host), user_(user), pass_(pass), schema_(schema) {} // Initialize connection member variables and close empty body

    int run() { // Executes the database workflow and catches SQL or runtime exceptions
        try { // Begin try block to guard database connection and query operations
            DatabaseConnection db(host_, user_, pass_, schema_); // Instantiate DatabaseConnection to connect to EECS MySQL server
            SchemaBuilder(db).build(); // Drop, recreate, and populate all five Assignment 7 tables
            QueryRunner(db).runAll(); // Run all 12 queries sequentially and print formatted tables
            return 0; // Return exit status 0 indicating successful program completion
        } catch (sql::SQLException& e) { // Catch block for MySQL Connector/C++ database exceptions
            std::cerr << "SQL error: " << e.what() // Print SQL error message to standard error stream
                      << " (MySQL error code: " << e.getErrorCode() // Print numeric MySQL vendor error code
                      << ", SQLState: " << e.getSQLState() << ")\n"; // Print 5-character ANSI SQLState code and newline
            return 1; // Return non-zero exit status 1 to indicate SQL failure
        } catch (std::exception& e) { // Catch block for standard C++ runtime exceptions
            std::cerr << "Error: " << e.what() << "\n"; // Print standard exception description to standard error
            return 1; // Return non-zero exit status 1 to indicate general failure
        } // End of exception handling blocks
    } // End of Application::run method body

private: // Begin private connection configuration fields
    std::string host_, user_, pass_, schema_; // Strings storing MySQL server URI, username, password, and schema name
}; // End of Application class definition

// ============================================================================
// Function: main
// Source: Baseline entry point by Claude (https://claude.ai); updated by
//         Jagannath Sritinath Nair with KU EECS MySQL server defaults.
// Purpose: Parses optional CLI arguments (or uses EECS MySQL defaults) and
//          launches the Application controller.
// ============================================================================
int main(int argc, char* argv[]) { // Program entry point accepting optional command-line arguments
    std::string host   = argc > 1 ? argv[1] : "tcp://mysql.eecs.ku.edu:3306"; // Use CLI host if given, else default to EECS MySQL host
    std::string user   = argc > 2 ? argv[2] : "348f26_j339s372"; // Use CLI user if given, else default to Jagannath's MySQL user
    std::string pass   = argc > 3 ? argv[3] : "T7aBhaQLVixu"; // Use CLI password if given, else default to Jagannath's MySQL password
    std::string schema = argc > 4 ? argv[4] : "348f26_j339s372"; // Use CLI schema if given, else default to Jagannath's MySQL schema

    Application app(host, user, pass, schema); // Instantiate Application controller with resolved MySQL credentials
    return app.run(); // Execute the full database workflow and return its exit code to the OS
} // End of main function body
