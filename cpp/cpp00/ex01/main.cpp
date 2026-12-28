#include "PhoneBook.hpp"

/**
 * @brief Main entry point for the My Awesome PhoneBook application.
 * 
 * Provides an interactive loop handling ADD, SEARCH, and EXIT commands.
 * 
 * @return int Exit status code (0 on success).
 */
int main() {
    PhoneBook phoneBook;
    std::string command;

    while (true) {
        std::cout << "Enter command (ADD, SEARCH, EXIT): ";
        if (!std::getline(std::cin, command)) {
            // Handles EOF (Ctrl+D) gracefully
            std::cout << "\nExiting..." << std::endl;
            break;
        }

        if (command == "ADD") {
            phoneBook.addContact();
        } else if (command == "SEARCH") {
            phoneBook.searchContact();
        } else if (command == "EXIT") {
            break;
        }
    }
    return 0;
}