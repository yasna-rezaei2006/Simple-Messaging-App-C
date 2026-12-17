#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(dir) _mkdir(dir)
#else
#include <sys/stat.h>
#include <sys/types.h>
#define MKDIR(dir) mkdir(dir, 0755)
#endif

// =================== Constants Definition ===================
#define MAX_USERNAME 50
#define MAX_PASSWORD 50
#define MAX_MESSAGE 500
#define MAX_MESSAGES 1000
#define DATA_FOLDER "messenger_data/"
#define USERS_FILE "messenger_data/users.txt"
#define MAX_INPUT_ATTEMPTS 3
#define ACTIVITY_FILE "messenger_data/activity.txt"

// =================== Structures ===================
typedef struct {
    char sender[MAX_USERNAME];
    char receiver[MAX_USERNAME];
    char text[MAX_MESSAGE];
    time_t timestamp;
} Message;

typedef struct {
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    int messageCount;
    Message inbox[MAX_MESSAGES];
    Message sent[MAX_MESSAGES];
} User;

// =================== Helper Functions ===================
void createDataFolder()
 {
    if (MKDIR(DATA_FOLDER) != 0) {
    	// Folder might already exist
    }
}

void getSafeInput(char *buffer, int size, const char *prompt)
 {
    printf("%s", prompt);
    
    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    
    // Remove newline character
    buffer[strcspn(buffer, "\n")] = '\0';
    
    while (isspace((unsigned char)buffer[0]))
	 {
        memmove(buffer, buffer + 1, strlen(buffer));
    }
    
    int len = strlen(buffer);
    while (len > 0 && isspace((unsigned char)buffer[len - 1])) {
        buffer[len - 1] = '\0';
        len--;
    }
}

void clearScreen()
 {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void showHeader(const char *title)
 {
    clearScreen();
    printf("\n");
    printf("========================================\n");
    printf("       Messenger System - %s\n", title);
    printf("========================================\n");
}

void makeInboxFilename(char *username, char *buffer)
 {
    snprintf(buffer, 100, "%sinbox_%s.txt", DATA_FOLDER, username);
}

void makeSentFilename(char *username, char *buffer) 
{
    snprintf(buffer, 100, "%ssent_%s.txt", DATA_FOLDER, username);
}

void makeBlockFilename(char *username, char *buffer)
{
    snprintf(buffer, 100, "%sblock_%s.txt", DATA_FOLDER, username);
}

int isBlocked(char *receiver, char *sender)
{
    char blockFile[100];
    makeBlockFilename(receiver, blockFile);

    FILE *file = fopen(blockFile, "r");
    if (!file) return 0;

    char blockedUser[MAX_USERNAME];
    while (fscanf(file, "%s", blockedUser) == 1)
    {
        if (strcmp(blockedUser, sender) == 0)
        {
            fclose(file);
            return 1;
        }
    }

    fclose(file);
    return 0;
}
void unblockUser(char *username)
{
    showHeader("Unblock User");

    char blockFile[100];
    makeBlockFilename(username, blockFile);

    FILE *file = fopen(blockFile, "r");
    if (!file)
    {
        printf("No blocked users found.\n");
        printf("Press Enter...");
        getchar();
        return;
    }

    char blocked[MAX_USERNAME];
    char blockedUsers[100][MAX_USERNAME];
    int count = 0;

    printf("Blocked Users:\n");
    printf("-----------------------\n");

    while (fscanf(file, "%s", blocked) == 1)
    {
        printf("%d. %s\n", count + 1, blocked);
        strcpy(blockedUsers[count], blocked);
        count++;
    }
    fclose(file);

    if (count == 0)
    {
        printf("No blocked users.\n");
        printf("Press Enter...");
        getchar();
        return;
    }

    printf("\nEnter number to unblock: ");
    char input[10];
    getSafeInput(input, sizeof(input), "");

    int choice = atoi(input);
    if (choice < 1 || choice > count)
    {
        printf("Invalid selection.\n");
        printf("Press Enter...");
        getchar();
        return;
    }

    FILE *temp = fopen("temp_block.txt", "w");
    if (!temp)
    {
        printf("Error processing file.\n");
        printf("Press Enter...");
        getchar();
        return;
    }
    
     int i;
    for (i = 0; i < count; i++)
    {
        if (i != choice - 1)
        {
            fprintf(temp, "%s\n", blockedUsers[i]);
        }
    }

    fclose(temp);
    remove(blockFile);
    rename("temp_block.txt", blockFile);

    printf(" User '%s' unblocked successfully.\n", blockedUsers[choice - 1]);
    printf("Press Enter...");
    getchar();
}

void updateLastSeen(char *username) {
    FILE *file = fopen(ACTIVITY_FILE, "a");
    if (file) {
        time_t now = time(NULL);
        struct tm *timeinfo = localtime(&now);
        
        fprintf(file, "%s|%02d:%02d\n", 
                username, 
                timeinfo->tm_hour, 
                timeinfo->tm_min);
        fclose(file);
    }
}

void showLastSeen(char *username) {
    showHeader("Last Seen");
    
    FILE *file = fopen(ACTIVITY_FILE, "r");
    if (!file) {
        printf("No activity data available.\n");
        printf("Press Enter...");
        getchar();
        return;
    }
    
    char line[100];
    char userLastSeen[20] = "Never";
    char friends[100][MAX_USERNAME + 20];
    int count = 0;
    
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = '\0';
        
        char user[MAX_USERNAME];
        char timeStr[10];
        sscanf(line, "%[^|]|%s", user, timeStr);
        
        if (strcmp(user, username) == 0) {
            strcpy(userLastSeen, timeStr);
        }
        
        int found = 0;
        for (int i = 0; i < count; i++) {
            char existingUser[MAX_USERNAME];
            sscanf(friends[i], "%[^:]", existingUser);
            
            if (strcmp(existingUser, user) == 0) {
                sprintf(friends[i], "%s: %s", user, timeStr);
                found = 1;
                break;
            }
        }
        
        if (!found && strcmp(user, username) != 0) {
            sprintf(friends[count], "%s: %s", user, timeStr);
            count++;
        }
    }
    fclose(file);
    
    printf("Your last activity: %s\n\n", userLastSeen);
    
    printf("Friends' last seen:\n");
    printf("-------------------\n");
    
    if (count == 0) {
        printf("No friend activity found.\n");
    } else {
        int limit = (count > 10) ? 10 : count;
        for (int i = 0; i < limit; i++) {
            printf("%s\n", friends[i]);
        }
    }
    
    printf("\nPress Enter...");
    getchar();
}
// =================== Main Functions ===================
int signup()
 {
    showHeader("Sign Up");
    
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    char confirmPassword[MAX_PASSWORD];
    
    getSafeInput(username, sizeof(username), "Username: ");
    
    // Check username length
    if (strlen(username) < 3)
	 {
        printf("Error: Username must be at least 3 characters.\n");
        printf("Press Enter to continue...");
        getchar();
        return 0;
    }
    
    // Check if username already exists
    FILE *file = fopen(USERS_FILE, "r");
    if (file != NULL) {
        char existingUser[MAX_USERNAME];
        char existingPass[MAX_PASSWORD];
        
        while (fscanf(file, "%s %s", existingUser, existingPass) == 2) {
            if (strcmp(username, existingUser) == 0) {
                fclose(file);
                printf("Error: This username is already registered.\n");
                printf("Press Enter to continue...");
                getchar();
                return 0;
            }
        }
        fclose(file);
    }
    
    // Get password
    getSafeInput(password, sizeof(password), "Password: ");
    
    if (strlen(password) < 4) {
        printf("Error: Password must be at least 4 characters.\n");
        printf("Press Enter to continue...");
        getchar();
        return 0;
    }
    
    getSafeInput(confirmPassword, sizeof(confirmPassword), "Confirm Password: ");
    
    if (strcmp(password, confirmPassword) != 0) {
        printf("Error: Passwords do not match.\n");
        printf("Press Enter to continue...");
        getchar();
        return 0;
    }
    
    // Save new user
    file = fopen(USERS_FILE, "a");
    if (file == NULL)
	 {
        printf("Error: Cannot open users file.\n");
        return 0;
     }
    
    fprintf(file, "%s %s\n", username, password);
    fclose(file);
    
    // Create message files for new user
    char inboxFile[100];
    char sentFile[100];
    char blockFile[100];
    
    makeInboxFilename(username, inboxFile);
    makeSentFilename(username, sentFile);
    makeBlockFilename(username, blockFile);
    
    FILE *inbox = fopen(inboxFile, "w");
    FILE *sent = fopen(sentFile, "w");
    FILE *block = fopen(blockFile, "w");
    
    if (block) fclose(block);
    if (inbox) fclose(inbox);
    if (sent) fclose(sent);
    
    printf("\n Registration successful!\n");
    printf("Your username: %s\n", username);
    printf("Press Enter to continue...");
    getchar();
    
    return 1;
}

int login(char *loggedInUser)
 {
    showHeader("Login");
    
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    int attempts = 0;
    
    while (attempts < MAX_INPUT_ATTEMPTS) {
        getSafeInput(username, sizeof(username), "Username: ");
        getSafeInput(password, sizeof(password), "Password: ");
        
        FILE *file = fopen(USERS_FILE, "r");
        if (file == NULL)
		{
            printf("Error: Users file not found.\n");
            return 0;
        }
        
        char fileUser[MAX_USERNAME];
        char filePass[MAX_PASSWORD];
        int found = 0;
        
        while (fscanf(file, "%s %s", fileUser, filePass) == 2) {
            if (strcmp(username, fileUser) == 0 && 
                strcmp(password, filePass) == 0) {
                found = 1;
                break;
            }
        }
        
        fclose(file);
        
        if (found) {
            strcpy(loggedInUser, username);
            updateLastSeen(username);          
            printf("\nLogin successful!\n");
            printf("Welcome %s!\n", username);
            printf("Press Enter to continue...");
            getchar();
            return 1;
        } else {
            attempts++;
            printf("\n Incorrect username or password.\n");
            printf("Remaining attempts: %d\n", MAX_INPUT_ATTEMPTS - attempts);
            
            if (attempts < MAX_INPUT_ATTEMPTS) {
                printf("Press Enter to try again...");
                getchar();
                showHeader("Login");
            }
        }
    }
    
    printf("\n  Maximum attempts reached.\n");
    printf("Press Enter to return...");
    getchar();
    
    return 0;
}

void viewInbox(char *username) {
    showHeader("Inbox");
    
    char filename[100];
    makeInboxFilename(username, filename);
    
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf(" Inbox is empty.\n\n");
        printf("Press Enter to return...");
        getchar();
        return;
    }
    
    char line[MAX_MESSAGE + 100]; 
    int messageCount = 0;
    
    printf(" Received Messages:\n");
    printf("----------------------------------------\n");
    
    while (fgets(line, sizeof(line), file) != NULL) {
        messageCount++;
        line[strcspn(line, "\n")] = '\0';
        printf("%d. %s\n", messageCount, line);
    }
    
    fclose(file);
    
    if (messageCount == 0) {
        printf(" Inbox is empty.\n");
    } else {
        printf("\nTotal messages: %d\n", messageCount);
    }
    
    printf("\nPress Enter to return...");
    getchar();
}

void viewSent(char *username) {
    showHeader("Sent Messages");
    
    char filename[100];
    makeSentFilename(username, filename);
    
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf(" No sent messages found.\n\n");
        printf("Press Enter to return...");
        getchar();
        return;
    }
    
    char line[MAX_MESSAGE + 100];
    int messageCount = 0;
    
    printf(" Sent Messages:\n");
    printf("----------------------------------------\n");
    
    while (fgets(line, sizeof(line), file) != NULL) {
        messageCount++;
        line[strcspn(line, "\n")] = '\0';
        printf("%d. %s\n", messageCount, line);
    }
    
    fclose(file);
    
    if (messageCount == 0) {
        printf(" No sent messages found.\n");
    } else {
        printf("\nTotal sent messages: %d\n", messageCount);
    }
    
    printf("\nPress Enter to return...");
    getchar();
}

void sendMessage(char *sender) {
    showHeader("Send New Message");
    
    char receiver[MAX_USERNAME];
    char message[MAX_MESSAGE];
    
    getSafeInput(receiver, sizeof(receiver), "Receiver (username): ");
    
    // Check if user is not sending message to themselves
    if (strcmp(sender, receiver) == 0) {
        printf("  You cannot send message to yourself.\n");
        printf("Press Enter to return...");
        getchar();
        return;
    }
    
    // Check if receiver exists in system
    FILE *usersFile = fopen(USERS_FILE, "r");
    if (usersFile == NULL) {
        printf("Error accessing users file.\n");
        printf("Press Enter to return...");
        getchar();
        return;
    }
    
    char user[MAX_USERNAME];
    char pass[MAX_PASSWORD];
    int receiverFound = 0;
    
    while (fscanf(usersFile, "%s %s", user, pass) == 2) {
        if (strcmp(receiver, user) == 0) {
            receiverFound = 1;
            break;
        }
    }
    fclose(usersFile);
    
    if (!receiverFound) 
	{
        printf(" User '%s' not found.\n", receiver);
        printf("Press Enter to return...");
        getchar();
        return;
    }
    
    if (isBlocked(receiver, sender))
    {
    printf(" You are blocked by this user.\n");
    printf("Press Enter to return...");
    getchar();
    return;
    }
    
    // Get message text
    printf("Message text (max %d characters):\n", MAX_MESSAGE);
    printf("> ");
    getSafeInput(message, sizeof(message), "");
    
    if (strlen(message) == 0) 
	{
        printf("  Message cannot be empty.\n");
        printf("Press Enter to return...");
        getchar();
        return;
    }
    
    // Save message to receiver's inbox
    char receiverInbox[100];
    makeInboxFilename(receiver, receiverInbox);
    
    FILE *inboxFile = fopen(receiverInbox, "a");
    if (inboxFile != NULL) {
        time_t now = time(NULL);
        struct tm *timeinfo = localtime(&now);
        
        fprintf(inboxFile, "[%02d:%02d] From %s: %s\n",
                timeinfo->tm_hour, timeinfo->tm_min,
                sender, message);
        fclose(inboxFile);
    }
    
    // Save message to sender's sent file
    char senderSent[100];
    makeSentFilename(sender, senderSent);
    
    FILE *sentFile = fopen(senderSent, "a");
    if (sentFile != NULL) 
	{
        time_t now = time(NULL);
        struct tm *timeinfo = localtime(&now);
        
        fprintf(sentFile, "[%02d:%02d] To %s: %s\n",
                timeinfo->tm_hour, timeinfo->tm_min,
                receiver, message);
        fclose(sentFile);
    }
    
    printf("\n Message sent successfully!\n");
    printf("Press Enter to continue...");
    getchar();
}

void editAccount(char *username) 
    {
    int choice;
    char newPassword[MAX_PASSWORD];
    char confirmPassword[MAX_PASSWORD];
    
    do {
        showHeader("Edit Account");
        printf("User: %s\n\n", username);
        printf("1. Change Password\n");
        printf("2. Block a user\n");
        printf("3. UnBlock a user\n");
        printf("4. Return\n");
        printf("\nChoice: ");
        
        char input[10];
        getSafeInput(input, sizeof(input), "");
        
        if (strlen(input) == 0 || !isdigit(input[0])) {
            printf("  Please enter a number.\n");
            printf("Press Enter to continue...");
            getchar();
            continue;
        }
        
        choice = atoi(input);
        
        switch (choice) {
            case 1: {
                showHeader("Change Password");
                
                getSafeInput(newPassword, sizeof(newPassword), "New Password: ");
                
                if (strlen(newPassword) < 4) {
                    printf("  Password must be at least 4 characters.\n");
                    printf("Press Enter to continue...");
                    getchar();
                    break;
                }
                
                getSafeInput(confirmPassword, sizeof(confirmPassword), "Confirm New Password: ");
                
                if (strcmp(newPassword, confirmPassword) != 0) {
                    printf(" Passwords do not match.\n");
                    printf("Press Enter to continue...");
                    getchar();
                    break;
                }
                
                // Read entire file and replace password
                FILE *originalFile = fopen(USERS_FILE, "r");
                if (originalFile == NULL) {
                    printf("Error opening users file.\n");
                    printf("Press Enter to continue...");
                    getchar();
                    break;
                }
                
                FILE *tempFile = fopen("temp_users.txt", "w");
                if (tempFile == NULL) {
                    printf("Error creating temporary file.\n");
                    fclose(originalFile);
                    printf("Press Enter to continue...");
                    getchar();
                    break;
                }
                
                char user[MAX_USERNAME];
                char pass[MAX_PASSWORD];
                int updated = 0;
                
                while (fscanf(originalFile, "%s %s", user, pass) == 2) {
                    if (strcmp(user, username) == 0) {
                        fprintf(tempFile, "%s %s\n", user, newPassword);
                        updated = 1;
                    } else {
                        fprintf(tempFile, "%s %s\n", user, pass);
                    }
                }
                
                fclose(originalFile);
                fclose(tempFile);
                
                if (updated) {
                    remove(USERS_FILE);
                    rename("temp_users.txt", USERS_FILE);
                    printf("\n Password changed successfully.\n");
                } else {
                    remove("temp_users.txt");
                    printf(" Error updating password.\n");
                }
                
                printf("Press Enter to continue...");
                getchar();
                break;
            }
                
            case 2:
           {  
               showHeader("Block User");
    
               char blockUser[MAX_USERNAME];
               getSafeInput(blockUser, sizeof(blockUser), "Enter username to block: ");
    
               if(strcmp(blockUser, username) == 0)
           {
             printf("You cannot block yourself.\n");
            printf("Press Enter...");
            getchar();
             break;
            }
    
           FILE *usersFile = fopen(USERS_FILE, "r");
           if (usersFile == NULL) 
		   {
           printf("Error accessing users database.\n");
           printf("Press Enter...");
           getchar();
           break;
          }
    
    char user[MAX_USERNAME];
    char pass[MAX_PASSWORD];
    int userExists = 0;
    
    while (fscanf(usersFile, "%s %s", user, pass) == 2) {
        if (strcmp(blockUser, user) == 0) {
            userExists = 1;
            break;
        }
    }
    fclose(usersFile);
    
    if (!userExists) 
	{
        printf("User '%s' does not exist in the system.\n", blockUser);
        printf("Press Enter...");
        getchar();
        break;
    }
    
    char blockFile[100];
    makeBlockFilename(username, blockFile);
    
    FILE *file = fopen(blockFile, "r");
    if (file) {
        char alreadyBlocked[MAX_USERNAME];
        while (fscanf(file, "%s", alreadyBlocked) == 1) {
            if (strcmp(alreadyBlocked, blockUser) == 0) {
                printf("User '%s' is already blocked.\n", blockUser);
                fclose(file);
                printf("Press Enter...");
                getchar();
                return;
            }
        }
        fclose(file);
    }
    
    file = fopen(blockFile, "a");
    if (!file) {
        printf("Error opening block list.\n");
        printf("Press Enter...");
        getchar();
        break;
    }
    
    fprintf(file, "%s\n", blockUser);
    fclose(file);
    
    printf("User '%s' blocked successfully.\n", blockUser);
    printf("Press Enter...");
    getchar();
    break;
    }	
			
			case 3:
				{
					unblockUser(username);
					break;
				}
            case 4:
                return;
                
            default:
                printf("  Invalid option.\n");
                printf("Press Enter to continue...");
                getchar();
        }
    } while (choice != 4);
}

void deleteAccount(char *username)
 {
    showHeader("Delete Account");
    
    printf("  SERIOUS WARNING \n\n");
    printf("By deleting your account:\n");
    printf(" All your messages will be deleted\n");
    printf(" Your account cannot be recovered\n");
    printf(" All your data will be permanently removed\n\n");
    
    char confirm[10];
    getSafeInput(confirm, sizeof(confirm), "Are you sure? (yes/no): ");
    
    if (strcmp(confirm, "yes") != 0 && 
        strcmp(confirm, "y") != 0 &&
        strcmp(confirm, "Yes") != 0 &&
        strcmp(confirm, "YES") != 0) {
        printf("Account deletion cancelled.\n");
        printf("Press Enter to continue...");
        getchar();
        return;
    }
    
    char password[MAX_PASSWORD];
    getSafeInput(password, sizeof(password), "Enter your password to confirm: ");
    
    // Verify password
    FILE *usersFile = fopen(USERS_FILE, "r");
    if (usersFile == NULL)
	 {
        printf("Error verifying information.\n");
        printf("Press Enter to continue...");
        getchar();
        return;
    }
    
    char user[MAX_USERNAME];
    char pass[MAX_PASSWORD];
    int authenticated = 0;
    
    while (fscanf(usersFile, "%s %s", user, pass) == 2) {
        if (strcmp(user, username) == 0 && strcmp(pass, password) == 0) 
		{
            authenticated = 1;
            break;
        }
    }
    fclose(usersFile);
    
    if (!authenticated) 
	{
        printf(" Incorrect password.\n");
        printf("Press Enter to continue...");
        getchar();
        return;
    }
    
    // Remove user from users.txt file
    usersFile = fopen(USERS_FILE, "r");
    FILE *tempFile = fopen("temp_users.txt", "w");
    
    if (usersFile == NULL || tempFile == NULL)
	 {
        printf("Error processing files.\n");
        if (usersFile) fclose(usersFile);
        if (tempFile) fclose(tempFile);
        printf("Press Enter to continue...");
        getchar();
        return;
    }
    
    while (fscanf(usersFile, "%s %s", user, pass) == 2) 
	{
        if (strcmp(user, username) != 0) {
            fprintf(tempFile, "%s %s\n", user, pass);
        }
    }
    
    fclose(usersFile);
    fclose(tempFile);
    
    remove(USERS_FILE);
    rename("temp_users.txt", USERS_FILE);
    
    // Delete user's message files
    char inboxFile[100];
    char sentFile[100];
    
    makeInboxFilename(username, inboxFile);
    makeSentFilename(username, sentFile);
    
    remove(inboxFile);
    remove(sentFile);
    
    char blockFile[100];
    makeBlockFilename(username,blockFile);
    remove(blockFile);
    
    printf("\n Account '%s' deleted successfully.\n", username);
    printf("Press Enter to continue...");
    getchar();
}

void userMenu(char *username)
 {
    int choice;
    
    do {
        showHeader("Main Menu");
        printf(" User: %s\n\n", username);
        
        printf(" 1. Inbox\n");
        printf(" 2. Sent Messages\n");
        printf(" 3. Send New Message\n");
        printf(" 4. Edit Account\n");
        printf(" 5. Delete Account\n");
        printf(" 6. Last Seen Activity\n");
        printf(" 7. Logout\n");
        
        printf("\nChoice: ");
        
        char input[10];
        getSafeInput(input, sizeof(input), "");
        
        if (strlen(input) == 0 || !isdigit(input[0])) 
		{
            printf("  Please enter a number.\n");
            printf("Press Enter to continue...");
            getchar();
            continue;
        }
        
        choice = atoi(input);
        
        switch (choice)
		 {
            case 1:
                viewInbox(username);
                break;
                
            case 2:
                viewSent(username);
                break;
                
            case 3:
                sendMessage(username);
                break;
                
            case 4:
                editAccount(username);
                break;
                
            case 5:
                deleteAccount(username);
                if (choice == 5) return;
                break;
                
            case 6:  // Last Seen Activity
                showLastSeen(username);
                break;
                
            case 7:
                printf("\nLogging out...\n");
                printf("Press Enter to continue...");
                getchar();
                break;
                
            default:
                printf("  Invalid option.\n");
                printf("Press Enter to continue...");
                getchar();
        }
    } while (choice != 7);
}

// =================== Main Function ===================
int main()
 {
    // Set encoding for UTF-8 support
    #ifdef _WIN32
        system("chcp 65001 > nul");  // UTF-8 in Windows
    #endif
    
    createDataFolder();  // Create data folder
    
    int mainChoice;
    char loggedInUser[MAX_USERNAME] = "";
    
    do 
	{
        showHeader("Messenger System");
        
        if (strlen(loggedInUser) == 0) 
		{
            // Main menu (before login)
            printf("1. Login\n");
            printf("2. Sign Up\n");
            printf("3. Exit\n");
            
            printf("\nChoice: ");
            
            char input[10];
            getSafeInput(input, sizeof(input), "");
            
            if (strlen(input) == 0 || !isdigit(input[0])) 
			{
                printf("  Please enter a number.\n");
                printf("Press Enter to continue...");
                getchar();
                continue;
            }
            
            mainChoice = atoi(input);
            
            switch (mainChoice) 
			{
                case 1:
                    if (login(loggedInUser)) 
					{
                        userMenu(loggedInUser);
                        loggedInUser[0] = '\0';  // Logout
                    }
                    break;
                    
                case 2:
                    signup();
                    break;
                    
                case 3:
                    showHeader("Exit");
                    printf("\n Thank you for using\n");
                    printf("Messenger System\n");
                    printf("\nPress Enter to exit...");
                    getchar();
                    break;
                    
                default:
                    printf("?  Invalid option.\n");
                    printf("Press Enter to continue...");
                    getchar();
            }
        }
        
    } while (mainChoice != 3);
    
    return 0;
}
