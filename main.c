//Name : M.Rupa mani latha
//Batch : 26022_290
#include <stdio.h>
#include <string.h>
void view(FILE *fp, char filename[]);
void edit(FILE *fp, char filename[], int choice, char newdata[]);
void display_help();
// Displays the application usage and available command-line options.
void display_help()
{
    printf("\nMP3 Tag Reader and Editor\n");
    printf("------------------------\n");
    // Show the different ways to run the application.
    printf("\nUsage:\n");
    printf("./we -h\n");
    printf("./we -v\n");
    printf("./we sample.mp3\n");
    printf("./we -t \"value\" sample.mp3\n");
    // Display all supported tag editing options.
    printf("\nOptions:\n");
    printf("-t  Modify Title\n");
    printf("-T  Modify Track\n");
    printf("-a  Modify Artist\n");
    printf("-A  Modify Album\n");
    printf("-y  Modify Year\n");
    printf("-c  Modify Comment\n");
    printf("-g  Modify Genre\n");
    printf("-h  Display help\n");
    printf("-v  Display application version\n");
}
int main(int argc, char *argv[])
{
    FILE *fp;
    int choice, edit_choice;
    char filename[100];
    char newdata[50];
    // Check whether the user requested the help information.
    if(argc == 2 && strcmp(argv[1], "-h") == 0)
    {
        display_help();
        return 0;
    }
    // Display the application version when -v is entered.
    if(argc == 2 && strcmp(argv[1], "-v") == 0)
    {
        printf("MP3 Tag Reader and Editor Version 1.0\n");
        return 0;
    }
    // Check whether an option is given without its required arguments.
    if(argc == 2 && argv[1][0] == '-')
    {
        printf("Missing arguments\n");
        display_help();
        return 1;
    }
    // Three arguments are not valid for the supported command formats.
    if(argc == 3)
    {
        printf("Missing arguments\n");
        display_help();
        return 1;
    }

    // Command-line view: ./we filename.mp3
    if(argc == 2)
    {
        // Open the MP3 file in read-only binary mode.
        fp = fopen(argv[1], "rb");

        if(fp == NULL)
        {
            printf("File not found\n");
            return 1;
        }

        // Display the tag information from the given file.
        view(fp, argv[1]);

        // Close the file after viewing.
        fclose(fp);
        return 0;
    }

    // Command-line edit: ./we -option "new value" filename.mp3
    if(argc == 4)
    {
        // Identify which tag the user wants to modify.
        if(strcmp(argv[1], "-t") == 0)
            edit_choice = 1;
        else if(strcmp(argv[1], "-a") == 0)
            edit_choice = 2;
        else if(strcmp(argv[1], "-A") == 0)
            edit_choice = 3;
        else if(strcmp(argv[1], "-y") == 0)
            edit_choice = 4;
        else if(strcmp(argv[1], "-g") == 0)
            edit_choice = 5;
        else if(strcmp(argv[1], "-c") == 0)
            edit_choice = 6;
        else if(strcmp(argv[1], "-T") == 0)
            edit_choice = 7;
        else
        {
            // Display an error if the option is not supported.
            printf("Invalid option\n");
            display_help();
            return 1;
        }

        // Open the MP3 file in read and write binary mode.
        fp = fopen(argv[3], "rb+");

        if(fp == NULL)
        {
            printf("File not found\n");
            return 1;
        }

        // Pass the file, filename, selected field and new value to edit().
        edit(fp, argv[3], edit_choice, argv[2]);
        return 0;
    }

    // Reject any other unsupported command-line arguments.
    if(argc > 1)
    {
        printf("Invalid arguments\n");
        display_help();
        return 1;
    }

    // Interactive menu: runs repeatedly until the user selects Exit.
    do
    {
        printf("\nChoose the operation\n");
        printf("1. View\n");
        printf("2. Edit\n");
        printf("3. Exit\n");
        printf("4. Help\n");
        printf("Enter your choice: ");

        // Read the user's menu selection.
        if(scanf("%d", &choice) != 1)
            return 1;

        // View operation.
        if(choice == 1)
        {
            printf("Enter valid filename: ");

            // Read the MP3 filename.
            if(scanf("%99s", filename) != 1)
                return 1;

            // Open the file in read-only binary mode.
            fp = fopen(filename, "rb");

            if(fp == NULL)
            {
                printf("File not found\n");
                continue;
            }

            // Display the metadata of the selected MP3 file.
            view(fp, filename);
            fclose(fp);
        }
        // Edit operation.
        else if(choice == 2)
        {
            printf("Enter valid filename: ");

            // Read the filename before selecting the tag.
            if(scanf("%99s", filename) != 1)
                return 1;

            // Display the available fields that can be modified.
            printf("\n1. Title");
            printf("\n2. Artist");
            printf("\n3. Album");
            printf("\n4. Year");
            printf("\n5. Genre");
            printf("\n6. Comment");
            printf("\n7. Track");
            printf("\nEnter field choice: ");

            // Read the field number selected by the user.
            if(scanf("%d", &edit_choice) != 1)
                return 1;

            // Only choices from 1 to 7 are accepted.
            if(edit_choice < 1 || edit_choice > 7)
            {
                printf("Invalid tag choice\n");
                continue;
            }

            printf("Enter new value: ");

            // Read the new value, including spaces, until Enter is pressed.
            if(scanf(" %49[^\n]", newdata) != 1)
            {
                printf("Invalid input\n");
                continue;
            }

            // Open the file in read and write binary mode.
            fp = fopen(filename, "rb+");

            if(fp == NULL)
            {
                printf("File not found\n");
                continue;
            }

            // Pass the selected field and new value to the edit function.
            edit(fp, filename, edit_choice, newdata);
        }
        // Exit operation.
        else if(choice == 3)
        {
            printf("Exiting...\n");
        }
        // Help operation.
        else if(choice == 4)
        {
            // Display the same help information used by the -h option.
            display_help();
        }
        // Handle invalid menu choices.
        else
        {
            printf("Invalid choice\n");
        }

    } while(choice != 3);

    return 0;
}
