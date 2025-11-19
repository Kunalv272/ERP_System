Student ERP System (C++)
A high-performance, menu-driven CLI application for managing student records. This project demonstrates modern C++ practices, including Generic Programming (Templates), Multi-threading, and STL Data Structures.

🚀 Features
Hybrid Data Support: Handles two distinct student formats using C++ Templates:

IIIT Format: Alphanumeric Roll Numbers & String Course Codes (e.g., "IIIT2023001", "DSA").

IIT Format: Integer Roll Numbers & Integer Course Codes (e.g., 2023001, 101).

Concurrency: Implements Parallel Merge Sort using std::thread to sort student records faster on multi-core systems.

Fast Indexing: Uses std::unordered_map (Hash Map) to build a searchable index of courses, allowing O(1) average time complexity for course lookups.

Robust Input Handling: Custom input validation to prevent menu skipping and buffer errors.

CSV Parsing: Custom parser to load large datasets (students_3000.csv) with support for nested delimiters.

🛠️ Technical Stack
Language: C++17

Core Concepts: Templates, Smart Pointers (shared_ptr), Lambda Functions.

Concurrency: std::thread, std::mutex for thread-safe output.

Containers: vector, unordered_map, multiset.

⚙️ Installation & Compilation
Prerequisites
GCC/G++ compiler (supporting C++17).

Make (optional, for using the Makefile).

Method 1: Using Make (Recommended)
Bash

# Compile the project
make

# Run the application
./erp

# Clean up build files
make clean
Method 2: Manual Compilation
If you do not have make installed, you can compile directly using g++:

Bash

g++ -std=c++17 -O2 -Wall -Wextra -pthread erp_menu.cpp -o erp
./erp
Note: The -pthread flag is required for multi-threading support.

📖 Usage Guide
When you run the program (./erp), you will see the following menu. Here is the recommended workflow:

Load Data:

Select Option 2 to load the students_3000.csv file.

Or Select Option 1 to generate random demo data.

Build Index:

Critical Step: Select Option 6 to build the Hash Maps. Search queries will fail if this is skipped.

Sort (Optional):

Select Option 5 to sort data using parallel threads.

Query:

Select Option 9 (for IIIT) or Option 10 (for IIT).

Enter a course code (e.g., DSA for IIIT) and a grade threshold (e.g., 8.5).

📂 Project Structure
erp_menu.cpp: The main source code containing the Student class, logic, and menu loop.

students_3000.csv: Sample dataset containing 3000 student records.

Makefile: Build automation script.

🤝 Contributing
Fork the repository.

Create a feature branch (git checkout -b feature/NewFeature).

Commit your changes.

Push to the branch.

Open a Pull Request.