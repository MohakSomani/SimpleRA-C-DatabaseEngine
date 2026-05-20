import argparse
import csv
import random
import datetime
import os
import time

class DataGenerator:
    def __init__(self, seed=None):
        """Initialize the data generator with an optional seed for reproducibility."""
        if seed is not None:
            random.seed(seed)
            
    def generate_integer(self, min_val=0, max_val=1000000):
        """Generate a random integer within the given range."""
        return random.randint(min_val, max_val)
        
    def generate_float(self, min_val=0, max_val=1000000, decimals=2):
        """Generate a random float within the given range with specified decimal places."""
        val = random.uniform(min_val, max_val)
        return round(val, decimals)
    
    def generate_date_as_int(self, start_year=1970, end_year=2023):
        """Generate a date as an integer in format YYYYMMDD."""
        year = random.randint(start_year, end_year)
        month = random.randint(1, 12)
        # Handle different month lengths
        if month in [4, 6, 9, 11]:
            day = random.randint(1, 30)
        elif month == 2:
            # Simplified leap year handling
            day = random.randint(1, 28)
        else:
            day = random.randint(1, 31)
        return year * 10000 + month * 100 + day
    
    def generate_category(self, num_categories=6):
        """Generate a numerical category ID."""
        return random.randint(1, num_categories)
    
    def generate_from_list(self, options):
        """Generate a value from a provided list of options."""
        return random.choice(options)
    
    def generate_table(self, schema, num_rows, foreign_keys=None):
        """
        Generate a table based on a schema definition.
        
        Args:
            schema (dict): Dictionary mapping column names to generator functions
            num_rows (int): Number of rows to generate
            foreign_keys (dict): Dictionary mapping column names to lists of possible values
        
        Returns:
            list: List of dictionaries representing the generated rows
        """
        data = []
        for _ in range(num_rows):
            row = {}
            for column, generator_info in schema.items():
                if foreign_keys and column in foreign_keys:
                    row[column] = self.generate_from_list(foreign_keys[column])
                else:
                    generator_func = generator_info['generator']
                    args = generator_info.get('args', {})
                    row[column] = generator_func(**args)
            data.append(row)
        return data

def write_csv(data, filename, directory='.'):
    """Write data to a CSV file."""
    os.makedirs(directory, exist_ok=True)
    file_path = os.path.join(directory, filename)
    
    if not data:
        print(f"No data to write to {file_path}")
        return
    
    with open(file_path, 'w', newline='') as csvfile:
        writer = csv.DictWriter(csvfile, fieldnames=data[0].keys())
        writer.writeheader()
        writer.writerows(data)
    
    print(f"Generated {len(data)} rows in {file_path}")

def main():
    parser = argparse.ArgumentParser(description='Generate numerical test data for database testing')
    parser.add_argument('--customers', type=int, default=1000, help='Number of customer records')
    parser.add_argument('--orders', type=int, default=5000, help='Number of order records')
    parser.add_argument('--products', type=int, default=200, help='Number of product records')
    parser.add_argument('--order-items', type=int, default=15000, help='Number of order item records')
    parser.add_argument('--output-dir', type=str, default='test_data', help='Directory to save CSV files')
    parser.add_argument('--seed', type=int, default=None, help='Random seed for reproducibility')
    
    args = parser.parse_args()
    generator = DataGenerator(seed=args.seed)
    
    start_time = time.time()
    
    # Generate products
    product_schema = {
        'product_id': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 10000}},
        'price': {'generator': generator.generate_float, 'args': {'min_val': 5, 'max_val': 1000}},
        'category_id': {'generator': generator.generate_category, 'args': {'num_categories': 6}},
        'stock_quantity': {'generator': generator.generate_integer, 'args': {'min_val': 0, 'max_val': 1000}},
        'weight': {'generator': generator.generate_float, 'args': {'min_val': 0.1, 'max_val': 100}},
        'rating': {'generator': generator.generate_float, 'args': {'min_val': 1, 'max_val': 5}}
    }
    
    print(f"Generating {args.products} products...")
    products = generator.generate_table(product_schema, args.products)
    product_ids = [product['product_id'] for product in products]
    write_csv(products, 'products.csv', args.output_dir)
    
    # Generate customers
    customer_schema = {
        'customer_id': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 10000}},
        'age': {'generator': generator.generate_integer, 'args': {'min_val': 18, 'max_val': 90}},
        'income': {'generator': generator.generate_integer, 'args': {'min_val': 20000, 'max_val': 200000}},
        'loyalty_score': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 100}},
        'region_id': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 50}},
        'registration_date': {'generator': generator.generate_date_as_int}
    }
    
    print(f"Generating {args.customers} customers...")
    customers = generator.generate_table(customer_schema, args.customers)
    customer_ids = [customer['customer_id'] for customer in customers]
    write_csv(customers, 'customers.csv', args.output_dir)
    
    # Generate orders
    order_schema = {
        'order_id': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 100000}},
        'customer_id': {'generator': generator.generate_from_list, 'args': {'options': customer_ids}},
        'order_date': {'generator': generator.generate_date_as_int},
        'status_id': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 4}},
        'total_amount': {'generator': generator.generate_float, 'args': {'min_val': 10, 'max_val': 5000}},
        'payment_method_id': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 5}}
    }
    
    print(f"Generating {args.orders} orders...")
    orders = generator.generate_table(order_schema, args.orders)
    order_ids = [order['order_id'] for order in orders]
    write_csv(orders, 'orders.csv', args.output_dir)
    
    # Generate order items
    order_item_schema = {
        'order_item_id': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 1000000}},
        'order_id': {'generator': generator.generate_from_list, 'args': {'options': order_ids}},
        'product_id': {'generator': generator.generate_from_list, 'args': {'options': product_ids}},
        'quantity': {'generator': generator.generate_integer, 'args': {'min_val': 1, 'max_val': 10}},
        'price': {'generator': generator.generate_float, 'args': {'min_val': 5, 'max_val': 1000}},
        'discount_percent': {'generator': generator.generate_float, 'args': {'min_val': 0, 'max_val': 50}}
    }
    
    print(f"Generating {args.order_items} order items...")
    order_items = generator.generate_table(order_item_schema, args.order_items)
    write_csv(order_items, 'order_items.csv', args.output_dir)
    
    end_time = time.time()
    print(f"Data generation completed in {end_time - start_time:.2f} seconds")

if __name__ == "__main__":
    main()
