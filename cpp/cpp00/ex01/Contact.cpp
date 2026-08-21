#include "Contact.hpp"

Contact::Contact() {}
Contact::~Contact() {}

// Helper to truncate text longer than 10 chars and append a dot
std::string Contact::_formatField(const std::string& str) const {
    if (str.length() > 10)
        return str.substr(0, 9) + ".";
    return str;
}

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

void Contact::displaySummary(int index) const {
    std::cout << "|" << std::setw(10) << index;
    std::cout << "|" << std::setw(10) << _formatField(_firstName);
    std::cout << "|" << std::setw(10) << _formatField(_lastName);
    std::cout << "|" << std::setw(10) << _formatField(_nickname);
    std::cout << "|" << std::endl;
}

void Contact::displayFull() const {
    std::cout << "First Name: " << _firstName << std::endl;
    std::cout << "Last Name: " << _lastName << std::endl;
    std::cout << "Nickname: " << _nickname << std::endl;
    std::cout << "Phone Number: " << _phoneNumber << std::endl;
    std::cout << "Darkest Secret: " << _darkestSecret << std::endl;
}