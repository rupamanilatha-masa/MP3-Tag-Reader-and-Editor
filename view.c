#include <stdio.h>
#include <string.h>
int view_id3v1(FILE *fp);
void view_id3v22(FILE *fp, unsigned char header[]);
void view(FILE *fp, char filename[]);
// Prints the heading with a separator line
void print_header(char heading[])
{
    printf("\n");
    printf("------------------------------------------------------------\n");
    printf("                    %s\n", heading);
    printf("------------------------------------------------------------\n");
}
// Removes extra spaces and null characters from the end of a string
void remove_spaces(char str[], int size)
{
    int i;
    // Start checking from the last character
    for(i = size - 1; i >= 0; i--)
    {
        // Replace trailing spaces and null characters with '\0'
        if(str[i] == ' ' || str[i] == '\0')
            str[i] = '\0';
        else
            break;
    }
}
// Returns the genre name based on the ID3 genre number
char *get_genre(int id)
{
    if(id == 13)
        return "Pop";
    else if(id == 0)
        return "Blues";
    else if(id == 1)
        return "Classic Rock";
    else if(id == 8)
        return "Jazz";
    else if(id == 17)
        return "Rock";
    else
        return "Unknown";
}
// Reads and displays ID3v1.0 or ID3v1.1 tag information
int view_id3v1(FILE *fp)
{
    unsigned char tag[128];
    char title[31], artist[31], album[31];
    char year[5], comment[31];
    int i, version;

    // ID3v1 tag is always stored in the last 128 bytes of the file
    // Move the file pointer to the end of the file
    if(fseek(fp, 0, SEEK_END) != 0)
        return 0;

    // Check whether the file contains at least 128 bytes
    if(ftell(fp) < 128)
        return 0;

    // Move to the beginning of the last 128 bytes
    if(fseek(fp, -128, SEEK_END) != 0)
        return 0;

    // Read the complete 128-byte ID3v1 tag
    if(fread(tag, 1, 128, fp) != 128)
        return 0;

    // The first three bytes must contain the characters "TAG"
    // If they do not match, an ID3v1 tag is not available
    if(tag[0] != 'T' || tag[1] != 'A' || tag[2] != 'G')
        return 0;

    // Extract title, artist and album from their fixed positions
    for(i = 0; i < 30; i++)
    {
        title[i] = tag[i + 3];
        artist[i] = tag[i + 33];
        album[i] = tag[i + 63];
    }

    // Add null characters to make the extracted values strings
    title[30] = '\0';
    artist[30] = '\0';
    album[30] = '\0';

    // Extract the four-character year
    for(i = 0; i < 4; i++)
        year[i] = tag[i + 93];
    year[4] = '\0';

    // In ID3v1.1, byte 125 is zero and byte 126 stores the track number
    // In ID3v1.0, all 30 bytes are used for the comment
    if(tag[125] == 0 && tag[126] != 0)
    {
        version = 1;

        // Read 28 bytes of comment for ID3v1.1
        for(i = 0; i < 28; i++)
            comment[i] = tag[i + 97];
        comment[28] = '\0';
    }
    else
    {
        version = 0;

        // Read 30 bytes of comment for ID3v1.0
        for(i = 0; i < 30; i++)
            comment[i] = tag[i + 97];
        comment[30] = '\0';
    }

    // Remove unwanted spaces from all extracted tag values
    remove_spaces(title, 30);
    remove_spaces(artist, 30);
    remove_spaces(album, 30);
    remove_spaces(year, 4);

    // Comment size depends on the ID3 version
    if(version == 1)
        remove_spaces(comment, 28);
    else
        remove_spaces(comment, 30);

    // Display the heading based on the detected ID3v1 version
    if(version == 1)
        print_header("ID3 v1.1 TAGS");
    else
        print_header("ID3 v1.0 TAGS");

    // Display all extracted tag information
    printf("  %-18s :  %s\n", "Title", title);
    printf("  %-18s :  %s\n", "Artist", artist);
    printf("  %-18s :  %s\n", "Album", album);
    printf("  %-18s :  %s\n", "Year", year);

    // Display the track number only for ID3v1.1
    if(version == 1)
        printf("  %-18s :  %d\n", "Track", tag[126]);

    // Display both genre name and its numeric ID
    printf("  %-18s :  %s (ID: %d)\n", "Genre", get_genre(tag[127]), tag[127]);
    printf("  %-18s :  %s\n", "Comment", comment);
    printf("------------------------------------------------------------\n");

    return 1;
}

// Converts text frame IDs into readable field names
void display_text_tag(char tag[])
{
    // Check the frame ID and print its corresponding field name
    if(strcmp(tag, "TIT2") == 0 || strcmp(tag, "TT2") == 0)
        printf("  %-18s :  ", "Title");
    else if(strcmp(tag, "TPE1") == 0 || strcmp(tag, "TP1") == 0)
        printf("  %-18s :  ", "Artist");
    else if(strcmp(tag, "TALB") == 0 || strcmp(tag, "TAL") == 0)
        printf("  %-18s :  ", "Album");
    else if(strcmp(tag, "TYER") == 0 || strcmp(tag, "TYE") == 0)
        printf("  %-18s :  ", "Year");
    else if(strcmp(tag, "TCON") == 0 || strcmp(tag, "TCO") == 0)
        printf("  %-18s :  ", "Genre");
    else if(strcmp(tag, "TRCK") == 0 || strcmp(tag, "TRK") == 0)
        printf("  %-18s :  ", "Track");
    else if(strcmp(tag, "TDRC") == 0)
        printf("  %-18s :  ", "Recording Date");
    else if(strcmp(tag, "TIT1") == 0)
        printf("  %-18s :  ", "Content Group");
    else if(strcmp(tag, "TIT3") == 0)
        printf("  %-18s :  ", "Subtitle");
    else if(strcmp(tag, "TCOM") == 0)
        printf("  %-18s :  ", "Composer");
    else if(strcmp(tag, "TPE2") == 0)
        printf("  %-18s :  ", "Album Artist");
    else if(strcmp(tag, "TCOP") == 0)
        printf("  %-18s :  ", "Copyright");
    else if(strcmp(tag, "TPUB") == 0)
        printf("  %-18s :  ", "Publisher");
    else if(strcmp(tag, "TSSE") == 0)
        printf("  %-18s :  ", "Software");
    else
        // Print the original frame ID if it is not in the above list
        printf("  %-18s :  ", tag);
}

// Displays the actual value stored inside a text frame
void display_text(unsigned char data[], int size)
{
    // A valid text frame must contain at least an encoding byte and text
    if(size <= 1)
        return;

    // Encoding 0 means ISO-8859-1 and encoding 3 means UTF-8
    if(data[0] == 0 || data[0] == 3)
    {
        // Add a null character at the end to print the data as a string
        data[size] = '\0';

        // Skip the first byte because it stores the text encoding
        printf("%s\n", data + 1);
    }
    else
        printf("Text encoding not supported\n");
}
// Extracts and displays the comment text along with its language
void display_comment(unsigned char data[], int size)
{
    int i;

    // A comment frame needs encoding, language and description information
    if(size < 5)
    {
        printf("Invalid comment frame\n");
        return;
    }

    // Support ISO-8859-1 and UTF-8 comment encodings
    if(data[0] == 0 || data[0] == 3)
    {
        // First byte is encoding and the next three bytes contain language
        // Search for the null character that marks the end of the description
        for(i = 4; i < size; i++)
        {
            if(data[i] == '\0')
                break;
        }

        // Text after the description separator is the actual comment
        if(i < size)
        {
            data[size] = '\0';
            printf("  %-18s :  [Language: %.3s] %s\n", "Comment", data + 1, data + i + 1);
        }
        else
            printf("Comment not found\n");
    }
    else
        printf("Comment encoding not supported\n");
}
// Reads and displays all supported ID3v2.2 frames
void view_id3v22(FILE *fp, unsigned char header[])
{
    unsigned long size;
    char tag[4];
    unsigned char frame_size[3];
    unsigned char data[100001];
    long tag_end;
    print_header("ID3 v2.2 TAGS");
    // Check the compression flag in the ID3 header
    // Compressed ID3v2.2 tags are not handled by this program
    if(header[5] & 0x40)
    {
        printf("Compressed ID3v2.2 tag is not supported\n");
        return;
    }
    // ID3 tag size uses four synchsafe bytes
    // Each size byte must be within the range 0 to 127
    if(header[6] > 127 || header[7] > 127 || header[8] > 127 || header[9] > 127)
    {
        printf("Invalid tag size\n");
        return;
    }
    // Convert the four size bytes into the total tag size
    tag_end = 10 + (header[6] * 2097152L + header[7] * 16384L + header[8] * 128L + header[9]);
    // Check whether the calculated tag size is within a reasonable limit
    if(tag_end < 10 || tag_end > 100000000)
    {
        printf("Invalid tag size\n");
        return;
    }
    // Continue reading frames until the end of the ID3v2.2 tag
    while(ftell(fp) + 6 <= tag_end)
    {
        // Read the three-character frame ID
        if(fread(tag, 1, 3, fp) != 3)
            break;
        tag[3] = '\0';
        // A zero byte indicates that no more frames are available
        if(tag[0] == 0)
            break;
        // Read the three-byte frame size
        if(fread(frame_size, 1, 3, fp) != 3)
            break;
        // Convert the three size bytes into an integer
        size = (unsigned long)frame_size[0] * 65536UL + (unsigned long)frame_size[1] * 256UL + frame_size[2];

        // Check for empty frames or frames extending beyond the tag
        if(size == 0 || size > (unsigned long)(tag_end - ftell(fp)))
            break;
        // Skip frames that are larger than the available data buffer
        if(size >= sizeof(data))
        {
            fseek(fp, (long)size, SEEK_CUR);
            continue;
        }
        // Text frames start with the character 'T'
        if(tag[0] == 'T')
        {
            // Read the complete text frame data
            if(fread(data, 1, (size_t)size, fp) != (size_t)size)
                break;

            // Display the frame name and its corresponding value
            display_text_tag(tag);
            display_text(data, (int)size);
        }
        // COM frame stores comment information
        else if(strcmp(tag, "COM") == 0)
        {
            // Read and display the comment frame
            if(fread(data, 1, (size_t)size, fp) != (size_t)size)
                break;
            display_comment(data, (int)size);
        }
        else
            // Skip frames that are not handled by this program
            fseek(fp, (long)size, SEEK_CUR);
    }
}
// Reads and displays ID3v2.3 and ID3v1 tag information
void view(FILE *fp, char filename[])
{
    unsigned long size;
    char tag[5];
    unsigned char frame_size[4];
    unsigned char frame_flags[2];
    unsigned char data[100001];
    unsigned char header[10];
    long tag_end, file_size;
    unsigned long ext_length;
    // Filename is not used inside this function
    (void)filename;
    // Move to the end of the file to calculate its size
    if(fseek(fp, 0, SEEK_END) != 0)
    {
        printf("File seek error\n");
        return;
    }
    // Get the current file position, which represents the file size
    file_size = ftell(fp);
    if(file_size < 0)
    {
        printf("File size error\n");
        return;
    }
    // Display the main program heading
    printf("\n");
    printf("============================================================\n");
    printf("                  MP3 TAG READER AND EDITOR\n");
    printf("============================================================\n");
    // A file smaller than 10 bytes cannot contain an ID3v2 header
    // Check whether an ID3v1 tag is available instead
    if(file_size < 10)
    {
        if(view_id3v1(fp) == 0)
            printf("\nID3 tag not found\n");
        return;
    }
    // Move the file pointer to the beginning and read the 10-byte ID3 header
    if(fseek(fp, 0, SEEK_SET) != 0)
        return;
    if(fread(header, 1, 10, fp) != 10)
    {
        printf("Invalid MP3 file\n");
        return;
    }
    // The first three bytes of an ID3 header must be "ID3"
    // If the signature is missing, check for an ID3v1 tag
    if(memcmp(header, "ID3", 3) != 0)
    {
        if(view_id3v1(fp) == 0)
            printf("\nID3 tag not found\n");
        return;
    }
    // ID3v2.4 is not supported in this program
    if(header[3] == 4)
    {
        printf("\nID3v2.4 is not supported\n");
        return;
    }
    // Process ID3v2.2 tags using the separate function
    if(header[3] == 2)
    {
        view_id3v22(fp, header);

        // Check and display ID3v1 information if available
        view_id3v1(fp);
        return;
    }
    // Accept only ID3v2.3 after checking the other supported versions
    if(header[3] != 3)
    {
        printf("\nUnsupported ID3 version\n");
        return;
    }
    print_header("ID3 v2.3 TAGS");
    // Check the unsynchronisation flag
    // If it is set, some tag data may require decoding
    if(header[5] & 0x80)
        printf("Warning: Unsynchronisation flag is set; data may need decoding\n");
    // Check whether all four tag size bytes are valid synchsafe values
    if(header[6] > 127 || header[7] > 127 || header[8] > 127 || header[9] > 127)
    {
        printf("Invalid tag size\n");
        return;
    }
    // Calculate the position where the ID3v2.3 tag ends
    tag_end = 10 + (header[6] * 2097152L + header[7] * 16384L + header[8] * 128L + header[9]);
    // The tag must not extend beyond the actual file size
    if(tag_end < 10 || tag_end > file_size)
    {
        printf("Invalid tag size\n");
        return;
    }
    // Check whether the extended header flag is set
    if(header[5] & 0x40)
    {
        unsigned char ext_size[4];
        // Read the four bytes that store the extended header size
        if(fread(ext_size, 1, 4, fp) != 4)
        {
            printf("Invalid extended header\n");
            return;
        }
        // Convert the four bytes into the extended header size
        ext_length = (unsigned long)ext_size[0] * 16777216UL + (unsigned long)ext_size[1] * 65536UL + (unsigned long)ext_size[2] * 256UL + ext_size[3];
        // Make sure the extended header does not go beyond the tag boundary
        if(ext_length > (unsigned long)(tag_end - ftell(fp)))
        {
            printf("Invalid extended header size\n");
            return;
        }
        // Skip the extended header and move to the first frame
        if(fseek(fp, (long)ext_length, SEEK_CUR) != 0)
        {
            printf("Extended header seek error\n");
            return;
        }
    }
    // Read each frame until the end of the ID3v2.3 tag
    while(ftell(fp) + 10 <= tag_end)
    {
        // Read the four-character frame ID
        if(fread(tag, 1, 4, fp) != 4)
            break;
        tag[4] = '\0';
        // Stop if an empty frame is found
        if(tag[0] == 0)
            break;
        // Read the four-byte frame size and two-byte frame flags
        if(fread(frame_size, 1, 4, fp) != 4)
            break;
        if(fread(frame_flags, 1, 2, fp) != 2)
            break;
        // Convert the four frame size bytes into an integer
        size = (unsigned long)frame_size[0] * 16777216UL + (unsigned long)frame_size[1] * 65536UL + (unsigned long)frame_size[2] * 256UL + frame_size[3];
        // Check whether the frame size is valid and within the tag boundary
        if(size == 0 || size > (unsigned long)(tag_end - ftell(fp)))
            break;
        // Skip frames that cannot fit into the data buffer
        if(size >= sizeof(data))
        {
            fseek(fp, (long)size, SEEK_CUR);
            continue;
        }
        // Text frames contain information such as title, artist and album
        if(tag[0] == 'T')
        {
            // Read the frame data before displaying its value
            if(fread(data, 1, (size_t)size, fp) != (size_t)size)
                break;

            // Convert the frame ID into a readable name and print its value
            display_text_tag(tag);
            display_text(data, (int)size);
        }
        // COMM frame contains comment and language information
        else if(strcmp(tag, "COMM") == 0)
        {
            // Read and display the comment frame
            if(fread(data, 1, (size_t)size, fp) != (size_t)size)
                break;
            display_comment(data, (int)size);
        }
        else
        {   // Skip unsupported frames and continue with the next frame
            fseek(fp, (long)size, SEEK_CUR);
        }
    }
    // Display ID3v1 information also, if the file contains that tag
    view_id3v1(fp);
}
