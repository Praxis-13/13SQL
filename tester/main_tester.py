from subprocess import Popen, PIPE
import sys


def parsing_tests():




    process = Popen(["-v"], executable="../bin/13sql", stdout=PIPE, stdin=PIPE, text=True)
    print(process.communicate("SELECT * FROM users;"))






def main():
    choice = "0"
    
    while choice != "4":
        print("\n--- 13SQL Tester ---")
        print("1. Test the parser")
        print("2. Test the tokenizer")
        print("4. Exit")
        print("--------------------")
        

        choice = input("\nSelect an option >> ").strip()

        if choice == "1":
            print("\n[*] Running Parser Tests...")
            parsing_tests()
            
        elif choice == "2":
            print("\n[*] Running Tokenizer Tests...")
            
        elif choice == "4":
            print("\nbye bye now")
            sys.exit(0)
            
        else:
            print("\n[!] Invalid choice. Try again.")

if __name__ == "__main__":
    main()