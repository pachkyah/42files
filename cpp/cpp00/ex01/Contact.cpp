#include "Contact.hpp"

/**
 * @brief Construct a new Contact:: Contact object.
 */
Contact::Contact() {}

/**
 * @brief Destroy the Contact:: Contact object.
 */
Contact::~Contact() {}

/**
 * @brief Formats a field string for tabular display (truncates if > 10 chars).
 * @param str The string to format.
 * @return std::string The formatted string.
 */
std::string Contact::_formatField(const std::string& str) const {
    if (str.length() > 10)
        return str.substr(0, 9) + ".";
    return str;
}

/**
 * @brief Helper function to prompt for and retrieve non-empty user input.
 * @param prompt The prompt message to display.
 * @return std::string The entered input string.
 */
static std::string getInput(const std::string& prompt) {
    std::string input;
    while (input.empty()) {
        std::cout << prompt;
        if (!std::getline(std::cin, input))
            return "";
        // Optional: trim whitespace or check if non-empty
    }
    return input;
}

/**
 * @brief Initializes contact fields by prompting the user for input.
 * @return true if all fields were successfully entered, false otherwise.
 */
bool Contact::init() {
    _firstName = getInput("Enter First Name: ");
    if (_firstName.empty()) return false;

    _lastName = getInput("Enter Last Name: ");
    if (_lastName.empty()) return false;

    _nickname = getInput("Enter Nickname: ");
    if (_nickname.empty()) return false;

    _phoneNumber = getInput("Enter Phone Number: ");
    if (_phoneNumber.empty()) return false;

    _darkestSecret = getInput("Enter Darkest Secret: ");
    if (_darkestSecret.empty()) return false;

    return true;
}

/**
 * @brief Displays a summary row of the contact for the phonebook list.
 * @param index The index of the contact in the phonebook.
 */
void Contact::displaySummary(int index) const {
    std::cout << "|" << std::setw(10) << index;
    std::cout << "|" << std::setw(10) << _formatField(_firstName);
    std::cout << "|" << std::setw(10) << _formatField(_lastName);
    std::cout << "|" << std::setw(10) << _formatField(_nickname);
    std::cout << "|" << std::endl;
}

/**
 * @brief Displays all detailed fields of the contact.
 */
void Contact::displayFull() const {
    std::cout << "First Name: " << _firstName << std::endl;
    std::cout << "Last Name: " << _lastName << std::endl;
    std::cout << "Nickname: " << _nickname << std::endl;
    std::cout << "Phone Number: " << _phoneNumber << std::endl;
    std::cout << "Darkest Secret: " << _darkestSecret << std::endl;
}