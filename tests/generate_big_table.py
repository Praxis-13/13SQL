import random

def generate_big_test(filename, num_rows=1000):
    with open(filename, 'w') as f:
        # Create customers table (8 columns)
        f.write("CREATE TABLE customers (id INT, name VARCHAR, age INT, active BOOL, credit_score INT, yearly_income INT, signup_year INT, has_premium BOOL);\n")
        f.write("SHOW TABLES;\n")
        f.write("SHOW TABLE customers;\n")
        
        # Create purchases table (8 columns)
        f.write("CREATE TABLE purchases (purchase_id INT, customer_id INT, amount INT, quantity INT, is_completed BOOL, discount_applied BOOL, rating INT, delivery_days INT);\n")
        f.write("SHOW TABLE purchases;\n")
        
        # Insert a lot of customers
        names = ["Alice", "Bob", "Charlie", "David", "Emma", "Frank", "Grace", "Henry", "Ivy", "Jack", 
                 "Kate", "Liam", "Mila", "Noah", "Olivia", "Philip", "Quinn", "Ryan", "Sophia", "Thomas"]
        
        for i in range(1, num_rows + 1):
            name = f"{random.choice(names)}_{i}"
            age = random.randint(18, 80)
            active = "true" if random.random() > 0.3 else "false"
            credit_score = random.randint(300, 850)
            yearly_income = random.randint(20000, 150000)
            signup_year = random.randint(2015, 2026)
            has_premium = "true" if random.random() > 0.5 else "false"
            f.write(f"INSERT INTO customers VALUES ({i}, '{name}', {age}, '{active}', {credit_score}, {yearly_income}, {signup_year}, '{has_premium}');\n")
            
        # Insert a lot of purchases
        for i in range(1, num_rows + 1):
            cust_id = random.randint(1, num_rows)
            amount = random.randint(5, 500)
            quantity = random.randint(1, 10)
            is_completed = "true" if random.random() > 0.15 else "false"
            discount_applied = "true" if random.random() > 0.7 else "false"
            rating = random.randint(1, 5)
            delivery_days = random.randint(1, 14)
            f.write(f"INSERT INTO purchases VALUES ({i}, {cust_id}, {amount}, {quantity}, '{is_completed}', '{discount_applied}', {rating}, {delivery_days});\n")
            
        # Perform SELECT queries to verify data persistence, filters, and projections on both tables
        # 1. Querying customers
        f.write("SELECT name, credit_score, yearly_income FROM customers WHERE signup_year = 2025;\n")
        f.write("SELECT id, yearly_income, has_premium FROM customers WHERE yearly_income > 120000;\n")
        
        # 2. Querying purchases
        f.write("SELECT purchase_id, customer_id, amount, rating FROM purchases WHERE rating = 5;\n")
        f.write("SELECT purchase_id, amount, quantity, delivery_days FROM purchases WHERE delivery_days < 3;\n")

if __name__ == "__main__":
    generate_big_test("tests/big_table_test.sql", 1000)
    print("Generated tests/big_table_test.sql successfully.")
