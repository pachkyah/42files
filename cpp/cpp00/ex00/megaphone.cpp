#include <iostream>
#include <cctype>

/**
 * @brief Main entry point for the megaphone program.
 * 
 * Converts all command line arguments to uppercase and prints them.
 * If no arguments are provided, prints a default loud message.
 * 
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return int Exit status code (0 on success).
 */
int main(int argc, char **argv)
{
    if (argc == 1)
    {
        std::cout << "* LOUD AND UNBEARABLE FEEDBACK NOISE *" << std::endl;
        return 0;
    }

    for (int i = 1; i < argc; ++i)
    {
        for (int j = 0; argv[i][j] != '\0'; ++j)
        {
            std::cout << static_cast<char>(std::toupper(argv[i][j]));
        }
    }
    std::cout << std::endl;

    return 0;
}