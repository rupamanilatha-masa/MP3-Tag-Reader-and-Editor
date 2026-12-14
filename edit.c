#include <stdio.h>
#include <string.h>
#include <stdlib.h>
// Converts a string into an integer and checks whether it is valid.
int get_number(char str[], int *number)
{
    char *end;
    long value;

    // Convert the string into a long integer.
    value = strtol(str, &end, 10);

    // If no number is present, return failure.
    if(end == str)
        return 0;

    // Skip trailing spaces, tabs and newline characters.
    while(*end == ' ' || *end == '\t' || *end == '\n')
        end++;

    // Reject the input if any extra characters are present.
    if(*end != '\0')
        return 0;
    // Accept only values between 0 and 255.
    if(value < 0 || value > 255)
        return 0;
    // Store the converted number through the pointer.
    *number = (int)value;
    return 1;
}
// Copies all remaining data from the source file to the destination file.
int copy_remaining(FILE *src, FILE *dest)
{
    unsigned char buffer[100000];
    size_t n;

    // Read the source file in blocks and write them into the temporary file.
    while((n = fread(buffer, 1, sizeof(buffer), src)) > 0)
    {
        if(fwrite(buffer, 1, n, dest) != n)
            return 0;
    }

    // Check whether any file reading error occurred.
    if(ferror(src))
        return 0;

    return 1;
}

// Updates the selected field in the ID3v1 tag.
int update_id3v1(FILE *fp, int choice, char newdata[])
{
    unsigned char tag1[128];
    int i, limit, genre, track;

    // Flush any pending file operations.
    if(fflush(fp) != 0)
        return 0;

    // Move to the end of the file.
    if(fseek(fp, 0, SEEK_END) != 0)
        return 0;

    // An ID3v1 tag occupies the last 128 bytes of the file.
    if(ftell(fp) < 128)
        return 0;

    // Move to the beginning of the last 128 bytes.
    if(fseek(fp, -128, SEEK_END) != 0)
        return 0;

    // Read the complete ID3v1 tag.
    if(fread(tag1, 1, 128, fp) != 128)
        return 0;

    // Check whether the tag starts with the ID3v1 signature "TAG".
    if(tag1[0] != 'T' || tag1[1] != 'A' || tag1[2] != 'G')
        return 0;

    // Update the Title field. It occupies 30 bytes.
    if(choice == 1)
    {
        limit = 30;

        // Clear the old title.
        for(i = 0; i < limit; i++)
            tag1[i + 3] = 0;

        // Copy the new title into the tag.
        for(i = 0; i < limit && newdata[i] != '\0'; i++)
            tag1[i + 3] = newdata[i];
    }
    // Update the Artist field.
    else if(choice == 2)
    {
        limit = 30;

        // Clear the old artist name.
        for(i = 0; i < limit; i++)
            tag1[i + 33] = 0;

        // Copy the new artist name.
        for(i = 0; i < limit && newdata[i] != '\0'; i++)
            tag1[i + 33] = newdata[i];
    }
    // Update the Album field.
    else if(choice == 3)
    {
        limit = 30;

        // Clear the old album name.
        for(i = 0; i < limit; i++)
            tag1[i + 63] = 0;

        // Copy the new album name.
        for(i = 0; i < limit && newdata[i] != '\0'; i++)
            tag1[i + 63] = newdata[i];
    }
    // Update the Year field. It occupies 4 bytes.
    else if(choice == 4)
    {
        limit = 4;

        // Clear the old year.
        for(i = 0; i < limit; i++)
            tag1[i + 93] = 0;

        // Copy the new year.
        for(i = 0; i < limit && newdata[i] != '\0'; i++)
            tag1[i + 93] = newdata[i];
    }
    // Update the Genre field.
    else if(choice == 5)
    {
        // Convert the genre number and validate it.
        if(!get_number(newdata, &genre))
            return 0;

        // Genre is stored in the last byte of the ID3v1 tag.
        tag1[127] = (unsigned char)genre;
    }
    // Update the Comment field.
    else if(choice == 6)
    {
        limit = 30;

        // In ID3v1.1, the comment occupies 28 bytes
        // because the next two bytes are reserved for the track number.
        if(tag1[125] == 0 && tag1[126] != 0)
            limit = 28;

        // Clear the old comment.
        for(i = 0; i < limit; i++)
            tag1[i + 97] = 0;

        // Copy the new comment.
        for(i = 0; i < limit && newdata[i] != '\0'; i++)
            tag1[i + 97] = newdata[i];
    }
    // Update the Track number.
    else if(choice == 7)
    {
        // Track number must be between 1 and 255.
        if(!get_number(newdata, &track) ||
           track < 1 || track > 255)
            return 0;

        // Store zero in the reserved byte and the track number next to it.
        tag1[125] = 0;
        tag1[126] = (unsigned char)track;
    }
    else
    {
        return 0;
    }

    // Move back to the beginning of the ID3v1 tag.
    if(fseek(fp, -128, SEEK_END) != 0)
        return 0;

    // Write the updated 128-byte tag into the file.
    if(fwrite(tag1, 1, 128, fp) != 128)
        return 0;

    // Make sure all changes are written successfully.
    if(fflush(fp) != 0)
        return 0;

    return 1;
}

// Main function used to edit ID3v2 and ID3v1 tags.
void edit(FILE *fp, char filename[], int choice, char newdata[])
{
    FILE *temp;

    // Buffers used to store ID3 headers, frames and frame data.
    unsigned char header[10];
    unsigned char frame[10];
    unsigned char data[100000];
    unsigned char size_bytes[4];

    char tag[5];
    char temp_filename[512];

    int version;
    int oldsize, newsize;
    int i, n, comment_pos;
    int found = 0, id3v1_found = 0;
    int error = 0;
    int number;

    unsigned long oldsize_value;
    long tag_end, new_tag_end, new_tag_size;
    long file_size;

    // Check whether the selected tag choice is valid.
    if(choice < 1 || choice > 7)
    {
        printf("Invalid tag choice\n");
        fclose(fp);
        return;
    }

    // Validate the Year input. It must contain exactly four digits.
    if(choice == 4)
    {
        if(strlen(newdata) != 4)
        {
            printf("Year must contain exactly 4 digits\n");
            fclose(fp);
            return;
        }

        // Check every character to ensure it is a digit.
        for(i = 0; i < 4; i++)
        {
            if(newdata[i] < '0' || newdata[i] > '9')
            {
                printf("Year must contain only digits\n");
                fclose(fp);
                return;
            }
        }
    }

    // Validate the Genre input as a number between 0 and 255.
    if(choice == 5)
    {
        if(!get_number(newdata, &number))
        {
            printf("Genre must be a number between 0 and 255\n");
            fclose(fp);
            return;
        }
    }

    // Validate the Track number. It must be between 1 and 255.
    if(choice == 7)
    {
        if(!get_number(newdata, &number) ||
           number < 1 || number > 255)
        {
            printf("Track must be a number between 1 and 255\n");
            fclose(fp);
            return;
        }
    }

    // Move to the end of the original file to calculate its size.
    if(fseek(fp, 0, SEEK_END) != 0)
    {
        printf("File seek error\n");
        fclose(fp);
        return;
    }

    file_size = ftell(fp);

    // Check whether the file size was obtained successfully.
    if(file_size < 0)
    {
        printf("File size error\n");
        fclose(fp);
        return;
    }

    // Return to the beginning of the original file.
    if(fseek(fp, 0, SEEK_SET) != 0)
    {
        printf("File seek error\n");
        fclose(fp);
        return;
    }

    version = 0;

    // Read the 10-byte ID3v2 header.
    if(fread(header, 1, 10, fp) == 10)
    {
        // Check whether the file contains the ID3 signature.
        if(memcmp(header, "ID3", 3) == 0)
        {
            // Identify the ID3 version using the version byte.
            if(header[3] == 2)
                version = 2;
            else if(header[3] == 3)
                version = 3;
            else if(header[3] == 4)
            {
                printf("ID3v2.4 is not supported\n");
                fclose(fp);
                return;
            }
            else
            {
                printf("Unsupported ID3 version\n");
                fclose(fp);
                return;
            }
        }
    }

    // If there is no ID3v2 header, start reading from the beginning.
    if(version == 0)
    {
        if(fseek(fp, 0, SEEK_SET) != 0)
        {
            printf("File seek error\n");
            fclose(fp);
            return;
        }
    }

    // Create a separate temporary filename.
    if(snprintf(temp_filename, sizeof(temp_filename),
                "%s.tmp", filename) >= (int)sizeof(temp_filename))
    {
        printf("Filename is too long\n");
        fclose(fp);
        return;
    }

    // Create a new temporary file without overwriting an existing file.
    temp = fopen(temp_filename, "w+bx");

    if(temp == NULL)
    {
        printf("Temporary file could not be created. Check whether it already exists.\n");
        fclose(fp);
        return;
    }

    // Process the ID3v2.2 or ID3v2.3 tag.
    if(version == 2 || version == 3)
    {
        // Check whether the unsynchronisation flag is enabled.
        if(header[5] & 0x80)
        {
            printf("Unsynchronised tags are not supported for editing\n");
            error = 1;
        }

        // ID3v2.2 compression is not supported.
        if(version == 2 && (header[5] & 0x40))
        {
            printf("Compressed ID3v2.2 tags are not supported\n");
            error = 1;
        }

        // ID3v2.3 extended headers are not supported.
        if(version == 3 && (header[5] & 0x40))
        {
            printf("Extended header editing is not supported\n");
            error = 1;
        }

        // Each ID3v2 tag size byte must be a 7-bit value.
        if(header[6] > 127 || header[7] > 127 ||
           header[8] > 127 || header[9] > 127)
        {
            printf("Invalid tag size\n");
            error = 1;
        }

        // Calculate the ending position of the ID3v2 tag.
        tag_end = 10 + (header[6] * 2097152L +
                        header[7] * 16384L +
                        header[8] * 128L +
                        header[9]);

        // Make sure the calculated tag boundary is within the file.
        if(tag_end < 10 || tag_end > file_size)
        {
            printf("Invalid tag size\n");
            error = 1;
        }

        // Copy the original 10-byte header into the temporary file.
        if(error == 0)
        {
            if(fwrite(header, 1, 10, temp) != 10)
                error = 1;
        }

        // Read and process each frame until the end of the ID3v2 tag.
        while(error == 0 && ftell(fp) < tag_end)
        {
            // ID3v2.3 uses a 10-byte frame header.
            if(version == 3)
            {
                // Check whether enough bytes are available for the frame header.
                if(tag_end - ftell(fp) < 10)
                {
                    error = 1;
                    break;
                }

                // Read the 10-byte frame header.
                if(fread(frame, 1, 10, fp) != 10)
                {
                    error = 1;
                    break;
                }

                // Extract the four-character frame ID.
                tag[0] = frame[0];
                tag[1] = frame[1];
                tag[2] = frame[2];
                tag[3] = frame[3];
                tag[4] = '\0';

                // A zero frame ID indicates padding.
                // Copy the remaining padding bytes and stop processing frames.
                if(tag[0] == 0)
                {
                    if(fwrite(frame, 1, 10, temp) != 10)
                        error = 1;

                    while(error == 0 && ftell(fp) < tag_end)
                    {
                        n = fgetc(fp);

                        if(n == EOF || fputc(n, temp) == EOF)
                        {
                            error = 1;
                            break;
                        }
                    }

                    break;
                }

                // Convert the four frame-size bytes into one integer.
                oldsize_value =
                    (unsigned long)frame[4] * 16777216UL +
                    (unsigned long)frame[5] * 65536UL +
                    (unsigned long)frame[6] * 256UL +
                    frame[7];

                // Validate the frame size before reading its data.
                if(oldsize_value == 0 ||
                   oldsize_value >= sizeof(data) ||
                   oldsize_value > (unsigned long)(tag_end - ftell(fp)))
                {
                    error = 1;
                    break;
                }

                oldsize = (int)oldsize_value;

                // Read the complete frame data.
                if(fread(data, 1, (size_t)oldsize, fp) != (size_t)oldsize)
                {
                    error = 1;
                    break;
                }

                // Compare the frame ID with the selected tag.
                if((choice == 1 && strcmp(tag, "TIT2") == 0) ||
                   (choice == 2 && strcmp(tag, "TPE1") == 0) ||
                   (choice == 3 && strcmp(tag, "TALB") == 0) ||
                   (choice == 4 && strcmp(tag, "TYER") == 0) ||
                   (choice == 5 && strcmp(tag, "TCON") == 0) ||
                   (choice == 6 && strcmp(tag, "COMM") == 0) ||
                   (choice == 7 && strcmp(tag, "TRCK") == 0))
                {
                    // Check whether the selected frame contains unsupported flags.
                    if((frame[8] & 0x20) || (frame[9] & 0xE0))
                    {
                        printf("Unsupported frame flags\n");
                        error = 1;
                        break;
                    }

                    // Only text encoding 0 is supported by this editing code.
                    if(oldsize < 1 || data[0] != 0)
                    {
                        printf("Only encoding 0 is supported for editing\n");
                        error = 1;
                        break;
                    }

                    // Calculate the new frame size.
                    if(choice == 6)
                    {
                        // A COMM frame contains encoding, language and description.
                        if(oldsize < 5)
                        {
                            error = 1;
                            break;
                        }

                        // Find the null character that marks the end of the description.
                        for(i = 4; i < oldsize; i++)
                        {
                            if(data[i] == '\0')
                                break;
                        }

                        if(i >= oldsize)
                        {
                            error = 1;
                            break;
                        }

                        // Keep the original comment description and replace only its text.
                        comment_pos = i + 1;
                        newsize = comment_pos + (int)strlen(newdata);
                    }
                    else
                    {
                        // For normal text frames, keep the encoding byte.
                        comment_pos = 1;
                        newsize = (int)strlen(newdata) + 1;
                    }

                    // Make sure the new frame data fits into the buffer.
                    if(newsize >= (int)sizeof(data))
                    {
                        error = 1;
                        break;
                    }

                    // Copy the original four-byte frame ID.
                    if(fwrite(frame, 1, 4, temp) != 4)
                    {
                        error = 1;
                        break;
                    }

                    // Convert the new frame size into four bytes.
                    size_bytes[0] = (newsize >> 24) & 0xFF;
                    size_bytes[1] = (newsize >> 16) & 0xFF;
                    size_bytes[2] = (newsize >> 8) & 0xFF;
                    size_bytes[3] = newsize & 0xFF;

                    // Write the new frame size and preserve the original frame flags.
                    if(fwrite(size_bytes, 1, 4, temp) != 4 ||
                       fwrite(frame + 8, 1, 2, temp) != 2)
                    {
                        error = 1;
                        break;
                    }

                    // For a comment frame, preserve its encoding, language and description.
                    if(choice == 6)
                    {
                        if(fwrite(data, 1, (size_t)comment_pos, temp) !=
                           (size_t)comment_pos)
                        {
                            error = 1;
                            break;
                        }
                    }
                    else
                    {
                        // For other text frames, preserve only the encoding byte.
                        if(fwrite(data, 1, 1, temp) != 1)
                        {
                            error = 1;
                            break;
                        }
                    }

                    // Write the new tag value into the temporary file.
                    if(fwrite(newdata, 1, strlen(newdata), temp) !=
                       strlen(newdata))
                    {
                        error = 1;
                        break;
                    }

                    // Mark that the selected ID3v2 frame was found and updated.
                    found = 1;
                }
                else
                {
                    // If this is not the selected frame, copy it without changes.
                    if(fwrite(frame, 1, 10, temp) != 10 ||
                       fwrite(data, 1, (size_t)oldsize, temp) != (size_t)oldsize)
                    {
                        error = 1;
                        break;
                    }
                }
            }
            // ID3v2.2 uses a 6-byte frame header.
            else
            {
                // Check whether enough bytes are available for the frame header.
                if(tag_end - ftell(fp) < 6)
                {
                    error = 1;
                    break;
                }

                // Read the 6-byte frame header.
                if(fread(frame, 1, 6, fp) != 6)
                {
                    error = 1;
                    break;
                }

                // Extract the three-character frame ID.
                tag[0] = frame[0];
                tag[1] = frame[1];
                tag[2] = frame[2];
                tag[3] = '\0';

                // A zero frame ID indicates padding.
                // Copy the remaining padding bytes and stop processing frames.
                if(tag[0] == 0)
                {
                    if(fwrite(frame, 1, 6, temp) != 6)
                        error = 1;

                    while(error == 0 && ftell(fp) < tag_end)
                    {
                        n = fgetc(fp);

                        if(n == EOF || fputc(n, temp) == EOF)
                        {
                            error = 1;
                            break;
                        }
                    }

                    break;
                }

                // Convert the three frame-size bytes into one integer.
                oldsize_value = (unsigned long)frame[3] * 65536UL +
                                (unsigned long)frame[4] * 256UL +
                                frame[5];

                // Validate the frame size before reading its data.
                if(oldsize_value == 0 ||
                   oldsize_value >= sizeof(data) ||
                   oldsize_value > (unsigned long)(tag_end - ftell(fp)))
                {
                    error = 1;
                    break;
                }

                oldsize = (int)oldsize_value;

                // Read the complete frame data.
                if(fread(data, 1, (size_t)oldsize, fp) != (size_t)oldsize)
                {
                    error = 1;
                    break;
                }

                // Compare the frame ID with the selected ID3v2.2 tag.
                if((choice == 1 && strcmp(tag, "TT2") == 0) ||
                   (choice == 2 && strcmp(tag, "TP1") == 0) ||
                   (choice == 3 && strcmp(tag, "TAL") == 0) ||
                   (choice == 4 && strcmp(tag, "TYE") == 0) ||
                   (choice == 5 && strcmp(tag, "TCO") == 0) ||
                   (choice == 6 && strcmp(tag, "COM") == 0) ||
                   (choice == 7 && strcmp(tag, "TRK") == 0))
                {
                    // Only text encoding 0 is supported.
                    if(oldsize < 1 || data[0] != 0)
                    {
                        error = 1;
                        break;
                    }

                    // Calculate the new frame size.
                    if(choice == 6)
                    {
                        // A COM frame contains encoding, language and description.
                        if(oldsize < 5)
                        {
                            error = 1;
                            break;
                        }

                        // Find the null character at the end of the description.
                        for(i = 4; i < oldsize; i++)
                        {
                            if(data[i] == '\0')
                                break;
                        }

                        if(i >= oldsize)
                        {
                            error = 1;
                            break;
                        }

                        // Preserve the description and replace only the comment text.
                        comment_pos = i + 1;
                        newsize = comment_pos + (int)strlen(newdata);
                    }
                    else
                    {
                        // For normal text frames, keep the encoding byte.
                        comment_pos = 1;
                        newsize = (int)strlen(newdata) + 1;
                    }

                    // ID3v2.2 stores frame size using only three bytes.
                    if(newsize > 0xFFFFFF)
                    {
                        error = 1;
                        break;
                    }

                    // Copy the original three-byte frame ID.
                    if(fwrite(frame, 1, 3, temp) != 3)
                    {
                        error = 1;
                        break;
                    }

                    // Convert the new frame size into three bytes.
                    size_bytes[0] = (newsize >> 16) & 0xFF;
                    size_bytes[1] = (newsize >> 8) & 0xFF;
                    size_bytes[2] = newsize & 0xFF;

                    // Write the updated frame size.
                    if(fwrite(size_bytes, 1, 3, temp) != 3)
                    {
                        error = 1;
                        break;
                    }

                    // Preserve the original comment description and language.
                    if(choice == 6)
                    {
                        if(fwrite(data, 1, (size_t)comment_pos, temp) !=
                           (size_t)comment_pos)
                        {
                            error = 1;
                            break;
                        }
                    }
                    else
                    {
                        // Preserve the encoding byte for other text frames.
                        if(fwrite(data, 1, 1, temp) != 1)
                        {
                            error = 1;
                            break;
                        }
                    }

                    // Write the new tag value.
                    if(fwrite(newdata, 1, strlen(newdata), temp) !=
                       strlen(newdata))
                    {
                        error = 1;
                        break;
                    }

                    // Mark that the selected ID3v2 frame was found and updated.
                    found = 1;
                }
                else
                {
                    // Copy all other frames without changing their contents.
                    if(fwrite(frame, 1, 6, temp) != 6 ||
                       fwrite(data, 1, (size_t)oldsize, temp) != (size_t)oldsize)
                    {
                        error = 1;
                        break;
                    }
                }
            }
        }

        // Confirm that the original ID3v2 tag was read up to its exact ending position.
        if(error == 0 && ftell(fp) != tag_end)
            error = 1;

        // Save the ending position of the newly created ID3v2 tag.
        new_tag_end = ftell(temp);

        // Copy the audio data and any remaining file contents.
        if(error == 0)
        {
            if(!copy_remaining(fp, temp))
                error = 1;
        }

        // Try to update the ID3v1 tag in the temporary file as well.
        if(error == 0)
        {
            if(update_id3v1(temp, choice, newdata))
                id3v1_found = 1;

            // Update the ID3v2 header size if either tag was updated.
            if(found == 1 || id3v1_found == 1)
            {
                // Calculate the new ID3v2 tag size, excluding the 10-byte header.
                new_tag_size = new_tag_end - 10;

                // Check whether the new tag size fits into the ID3v2 header.
                if(new_tag_size < 0 || new_tag_size > 0x0FFFFFFF)
                    error = 1;
                else
                {
                    // Store the updated tag size using four 7-bit bytes.
                    header[6] = (new_tag_size >> 21) & 0x7F;
                    header[7] = (new_tag_size >> 14) & 0x7F;
                    header[8] = (new_tag_size >> 7) & 0x7F;
                    header[9] = new_tag_size & 0x7F;

                    // Return to the beginning and write the updated header.
                    if(fseek(temp, 0, SEEK_SET) != 0 ||
                       fwrite(header, 1, 10, temp) != 10)
                        error = 1;
                }
            }
        }
    }
    // If the file does not contain an ID3v2 tag, copy the original file as it is.
    else
    {
        if(!copy_remaining(fp, temp))
            error = 1;

        // Try to update the ID3v1 tag in the temporary file.
        if(error == 0)
        {
            if(update_id3v1(temp, choice, newdata))
                id3v1_found = 1;
        }
    }

    // Close the original file after processing is complete.
    fclose(fp);

    // Close the temporary file and check for any writing errors.
    if(fclose(temp) != 0)
        error = 1;

    // If any error occurred, delete the temporary file.
    // The original MP3 file is not replaced.
    if(error == 1)
    {
        printf("Editing failed. Original file was not replaced.\n");
        remove(temp_filename);
        return;
    }

    // Replace the original file only if at least one tag was updated.
    if(found == 1 || id3v1_found == 1)
    {
        // Rename the temporary file with the original filename.
        if(rename(temp_filename, filename) == 0)
        {
            printf("Tag updated successfully\n");

            // Display whether both ID3v2 and ID3v1 tags were updated.
            if(found == 1 && id3v1_found == 1)
                printf("ID3v1 tag also updated\n");
            else if(found == 0 && id3v1_found == 1)
                printf("Only ID3v1 tag was updated\n");
        }
        else
        {
            // Keep the temporary file if replacing the original file fails.
            printf("Rename failed. Original file was not replaced.\n");
            printf("Temporary file is available: %s\n", temp_filename);
        }
    }
    else
    {
        // If the selected tag was not found, do not replace the original file.
        printf("Selected tag not found. Tag not updated.\n");
        remove(temp_filename);
    }
}
