// lseektest.c
// Shell program for testing lseek system call

#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

int main(int argc, char *argv[]) {
	int fd;
	char buffer[512];

	// Check if sufficient arguments are provided
	if(argc < 4) {
		printf(1, "Usage : lseektest <file_name> <offset> <string>\n");
		exit();
	}

	// Open the file with read / write access, create it if it doesn't exist
	fd = open(argv[1], O_CREATE | O_RDWR);
	if(fd < 0) {
		printf(1, "file open error\n");
		exit();
	}

	// Read the current contents of the file into buffer
	if(read(fd, (char *)buffer, sizeof(buffer)) < 0) {
		printf(1, "file read error 1.\n");
		exit();
	}

	printf(1, "Before : %s\n", buffer);
	
	// Convert the offset argument from string to integer
	int atoi_offset = 0;
	for(int i = 0; argv[2][i] != '\0'; i++) {
		atoi_offset = atoi_offset * 10 + (argv[2][i] - '0');
	}

	// Calculate the length of the string to be written
	int strlen = 0;
	while(argv[3][strlen] != '\0')
		strlen++;
	
	// Seek to the specified offset in the file
	if(lseek(fd, atoi_offset, 0) < 0 ) {
		printf(1, "lseek error 1.\n");
		exit();
	}

	// Write the new string at the specified offset
	if(write(fd, argv[3], strlen) < 0) {
		printf(1, "file write error\n");
		exit();
	}
	
	// Reset file pointer to the beginning of the file
	if(lseek(fd, 0, 0) < 0) {
		printf(1, "lseek error 2.\n");
		exit();
	}
	
	// memset(buffer, 0, sizeof(buffer));
	for(int i = 0; i < sizeof(buffer); i++) {
		buffer[i] = 0;
	}

	// Read the modified contents of the file into the buffer
	if(read(fd, (char *)buffer, sizeof(buffer)) < 0) {
		printf(1, "file read error 2.\n");
		exit();
	}

	printf(1, "After : %s\n", buffer);

	close(fd);

	exit();

}
