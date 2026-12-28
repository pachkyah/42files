#ifndef PHONEBOOK_HPP
# define PHONEBOOK_HPP

# include "Contact.hpp"

/**
 * @brief Manages a collection of up to 8 contacts with rolling replacement.
 */
class PhoneBook {
private:
    Contact _contacts[8];
    int     _totalContacts;
    int     _oldestIndex;

public:
    /**
     * @brief Construct a new Phone Book object.
     */
    PhoneBook();

    /**
     * @brief Destroy the Phone Book object.
     */
    ~PhoneBook();

    /**
     * @brief Prompts user for new contact details and adds it to the phonebook.
     */
    void addContact();

    /**
     * @brief Displays the list of all contacts and allows viewing details of a specific index.
     */
    void searchContact() const;
};

#endif