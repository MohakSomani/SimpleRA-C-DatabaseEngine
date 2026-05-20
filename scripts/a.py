import csv
import random
import numpy as np

# Number of columns and rows
num_columns = 300
num_rows = 300  # You can change this to the desired number of rows

# Define output CSV file
output_file = "RANDOM.csv"

# Write to CSV file
with open(output_file, mode='w', newline='') as file:
    writer = csv.writer(file)
    for _ in range(num_rows):
        row = [random.randint(1, 100) for _ in range(num_columns)]
        writer.writerow(row)  # Write row of data

print(f"CSV file '{output_file}' with {num_columns} columns and {num_rows} rows has been created successfully.")


# Read the original CSV file
data = []
with open(output_file, mode='r') as file:
    reader = csv.reader(file)
    for row in reader:
        data.append(row)

# Rotate the data 90 degrees
rotated_data = np.rot90(np.array(data, dtype=int), k=3)

# Define output CSV file for rotated data
rotated_output_file = "ROTATED_RANDOM.csv"

# Write the rotated data to a new CSV file
with open(rotated_output_file, mode='w', newline='') as file:
    writer = csv.writer(file)
    for row in rotated_data:
        writer.writerow(row)

print(f"CSV file '{rotated_output_file}' with rotated data has been created successfully.")