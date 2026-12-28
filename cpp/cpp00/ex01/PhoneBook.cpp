#include "PhoneBook.hpp"
#include <sstream>

/**
 * @brief Construct a new Phone Book:: Phone Book object.
 */
PhoneBook::PhoneBook() : _totalContacts(0), _oldestIndex(0) {}

/**
 * @brief Destroy the Phone Book:: Phone Book object.
 */
PhoneBook::~PhoneBook() {}

/**
 * @brief Prompts user for new contact details and adds it to the phonebook.
 */
void PhoneBook::addContact() {
    Contact newContact;

    if (!newContact.init())
        return ;

    _contacts[_oldestIndex] = newContact;
    _oldestIndex = (_oldestIndex + 1) % 8;
    if (_totalContacts < 8)
        _totalContacts++;

    std::cout << "Contact successfully added!" << std::endl;
}

/**
 * @brief Displays the list of all contacts and allows viewing details of a specific index.
 */
void PhoneBook::searchContact() const {
    if (_totalContacts == 0) {
        std::cout << "Phonebook is empty." << std::endl;
        return;
    }

    std::cout << "---------------------------------------------" << std::endl;
    std::cout << "|" << std::setw(10) << "Index"
              << "|" << std::setw(10) << "First Name"
              << "|" << std::setw(10) << "Last Name"
              << "|" << std::setw(10) << "Nickname" << "|" << std::endl;
    std::cout << "---------------------------------------------" << std::endl;

    for (int i = 0; i < _totalContacts; ++i) {
        _contacts[i].displaySummary(i);
    }
    std::cout << "---------------------------------------------" << std::endl;

    std::cout << "Enter index to view details: ";
    std::string input;
    if (!std::getline(std::cin, input))
        return;

    // Validate index
    if (input.length() == 1 && input[0] >= '0' && input[0] < ('0' + _totalContacts)) {
        int index = input[0] - '0';
        _contacts[index].displayFull();
    } else {
        std::cout << "Invalid index!" << std::endl;
    }
}