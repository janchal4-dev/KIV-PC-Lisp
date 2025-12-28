#ifndef FILEREADER_H
#define FILEREADER_H

int file_reader(const char *filename, char **out_buffer);

void free_buffer(char *buffer);

#endif
