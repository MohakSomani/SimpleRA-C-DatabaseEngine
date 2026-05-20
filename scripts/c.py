import pandas as pd

# Load CSV files
students_df = pd.read_csv("Students.csv")
courses_df = pd.read_csv("Courses.csv")
enrollments_df = pd.read_csv("Enrollments.csv")

# Sorting: Sort Students by CGPA (Descending)
sorted_students_df = students_df.sort_values(by="CGPA", ascending=False)
sorted_students_file = "Sorted_Students.csv"
sorted_students_df.to_csv(sorted_students_file, index=False)

# Grouping: Count Students in each Department
grouped_dept_df = students_df.groupby("Dept").size().reset_index(name="StudentCount")
grouped_dept_file = "Grouped_Dept.csv"
grouped_dept_df.to_csv(grouped_dept_file, index=False)

# Join: Merge Enrollments with Students
joined_df = enrollments_df.merge(students_df, on="StudID", how="inner")
joined_output_file = "Joined_Enrollments.csv"
joined_df.to_csv(joined_output_file, index=False)

print("Processing completed. Output files generated.")
