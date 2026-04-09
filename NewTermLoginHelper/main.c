//
//  main.c
//  NewTermLoginHelper
//
//  Created by Adam Demasi on 21/7/2022.
//

#include <errno.h>
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <TargetConditionals.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
	// Sanity check
	if (argc < 3 || strcmp(argv[0], "-NewTermLoginHelper") != 0) {
		fprintf(stderr, "This helper is used by NewTerm to launch a terminal process, and shouldn’t be run directly.\n");
		return 1;
	}

	// Become a controlling tty. Equivalent to what login_tty() does, according to FreeBSD source.
	if (setsid() != getpid()) {
		perror("setsid()");
	}

	if (ioctl(0, TIOCSCTTY, NULL) != 0) {
		perror("ioctl()");
	}

	// Change cwd to the one passed on the command line.
	chdir(argv[1]);

	// On jailbroken devices the helper is installed setuid root, so we can switch our real/effective
	// IDs to root before execing the login shell. If that is unavailable we just continue as-is.
	#if !TARGET_OS_SIMULATOR
	int runningAsRoot = 0;
	if (geteuid() == 0) {
		if (setgid(0) != 0) {
			perror("setgid()");
		}
		if (setuid(0) != 0) {
			perror("setuid()");
		}
		runningAsRoot = (getuid() == 0 && geteuid() == 0);
	}
	#endif

	// Construct command line to exec by replacing argv[2] with shell basename preceded by "-", which
	// indicates to the shell that it is being launched by login(1).
	char *program = malloc(strlen(argv[2]) + 1);
	strcpy(program, argv[2]);

	#if !TARGET_OS_SIMULATOR
	if (runningAsRoot) {
		setenv("HOME", argv[1], 1);
		setenv("LOGNAME", "root", 1);
		setenv("USER", "root", 1);
		setenv("SHELL", program, 1);
	}
	#endif

	asprintf(&argv[2], "-%s", basename(program));

	// Now exec the shell, using our supplied command line from argv[2] onwards.
	execvp(program, (char **)&argv[2]);

	// If we got to here, exec failed. Print the error.
	perror(program);
	return 1;
}
