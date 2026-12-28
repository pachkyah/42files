#ifndef CONTACT_HPP
# define CONTACT_HPP

# include <iostream>
# include <string>
# include <iomanip>

/**
 * @brief Represents an individual contact with personal details.
 */
class Contact {
private:
    std::string _firstName;
    std::string _lastName;
    std::string _nickname;
    std::string _phoneNumber;
    std::string _darkestSecret;

    /**
     * @brief Formats a field string for tabular display (truncates if > 10 chars).
     * @param str The string to format.
     * @return std::string The formatted string.
     */
    std::string _formatField(const std::string& str) const;

public:
    /**
     * @brief Construct a new Contact object.
     */
    Contact();

    /**
     * @brief Destroy the Contact object.
     */
    ~Contact();

    /**
     * @brief Initializes contact fields by prompting the user for input.
     * @return true if all fields were successfully entered, false otherwise.
     */
    bool init();

    /**
     * @brief Displays a summary row of the contact for the phonebook list.
     * @param index The index of the contact in the phonebook.
     */
    void displaySummary(int index) const;

    /**
     * @brief Displays all detailed fields of the contact.
     */
    void displayFull() const;
};

#endif