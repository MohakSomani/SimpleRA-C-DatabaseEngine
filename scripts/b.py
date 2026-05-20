import csv
import random

# Number of rows for each table
num_students = 1000
num_courses = 500
num_enrollments = 2000

# File paths
students_file = "Students.csv"
courses_file = "Courses.csv"
enrollments_file = "Enrollments.csv"

# Sample data pools
names = ["Alice", "Bob", "Charlie", "David", "Eve", "Frank", "Grace", "Hannah", "Ivy", "Jack"]
departments = ["CSE", "ECE", "ME", "CE", "EEE"]
courses = ["Math", "Physics", "Chemistry", "Biology", "CS", "Electronics"]
semesters = [1, 2, 3, 4, 5, 6, 7, 8]
grades = ["A", "B", "C", "D", "E", "F"]

# Generate Students table
with open(students_file, mode='w', newline='') as file:
    writer = csv.writer(file)
    writer.writerow(["StudID", "Name", "Age", "Dept", "CGPA"])
    for i in range(1, num_students + 1):
        writer.writerow([i, random.choice(names), random.randint(18, 25), random.choice(departments), round(random.uniform(6.0, 10.0), 2)])

# Generate Courses table
with open(courses_file, mode='w', newline='') as file:
    writer = csv.writer(file)
    writer.writerow(["RollNo", "CourseName", "Credits", "Semester"])
    for i in range(1, num_courses + 1):
        writer.writerow([i, random.choice(courses), random.randint(2, 5), random.choice(semesters)])

# Generate Enrollments table
with open(enrollments_file, mode='w', newline='') as file:
    writer = csv.writer(file)
    writer.writerow(["StudID", "CourseID", "Grade", "Year"])
    for i in range(1, num_enrollments + 1):
        writer.writerow([random.randint(1, num_students), random.randint(1, num_courses), random.choice(grades), random.randint(2015, 2025)])

print("Tables generated successfully!")
