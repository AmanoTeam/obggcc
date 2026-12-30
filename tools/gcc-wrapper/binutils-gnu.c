#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "fs/sep.h"
#include "fs/basename.h"
#include "fs/getexec.h"
#include "fs/parentpath.h"
#include "os/execv.h"
#include "errors.h"

static const char BIN_DIR[] = PATHSEP_M "bin";
static const char HYPHEN[] = "-";

#if defined(_WIN32)
	#define EXE ".exe"
#else
	#define EXE ""
#endif

static const char* const BINUTILS[] = {
	"addr2line" EXE,
	"ar" EXE,
	"as" EXE,
	"c++filt" EXE,
	"cpp" EXE,
	"dlltool" EXE,
	"dllwrap" EXE,
	"dwp" EXE,
	"elfedit" EXE,
	"gcc-ar" EXE,
	"gcc-nm" EXE,
	"gcc-ranlib" EXE,
	"gcov" EXE,
	"gcov-dump" EXE,
	"gcov-tool" EXE,
	"gprof" EXE,
	"gdb" EXE,
	"gdb-add-index" EXE,
	"gstack" EXE,
	"ld" EXE,
	"ld.bfd" EXE,
	"ld.gold" EXE,
	"lto-dump" EXE,
	"nm" EXE,
	"objcopy" EXE,
	"objdump" EXE,
	"ranlib" EXE,
	"readelf" EXE,
	"size" EXE,
	"strings" EXE,
	"strip" EXE,
	"windmc" EXE,
	"windres" EXE
};

static int binutils_matches(const char* const name) {
	
	size_t index = 0;
	const char* value = NULL;
	
	for (index = 0; index < sizeof(BINUTILS) / sizeof(*BINUTILS); index++) {
		value = BINUTILS[index];
		
		if (strcmp(name, value) == 0) {
			return 1;
		}
	}
	
	return 0;
	
}

static const char* binutils_match(const char* const file_name, int* const status) {
	
	const char* ptr = NULL;
	const char* name = NULL;
	
	if (binutils_matches(file_name)) {
		*status = 0;
		return file_name;
	}
	
	ptr = strchr(file_name, '\0');
	
	while (1) {
		const unsigned char ch = *ptr;
		
		if (ptr == file_name) {
			break;
		}
		
		if (ch == '-' && binutils_matches(ptr + 1)) {
			name = (ptr + 1);
		}
		
		ptr--;
	}
	
	if (name == NULL) {
		return NULL;
	}
	
	*status = 1;
	return name;
	
}

int main(int argc, char* argv[]) {
	
	int err = ERR_SUCCESS;
	
	char* app_filename = NULL;
	char* parent_directory = NULL;
	const char* file_name = NULL;
	
	const char* prefix = NULL;
	
	char* triplet = NULL;
	
	const char* name = NULL;
	char* executable = NULL;
	
	int status = 0;
	
	app_filename = get_app_filename();
	
	if (app_filename == NULL) {
		err = ERR_GET_APP_FILENAME_FAILURE;
		goto end;
	}
	
	file_name = basename(app_filename);
	
	parent_directory = malloc(strlen(app_filename) + 1);
	
	if (parent_directory == NULL) {
		err = ERR_MEM_ALLOC_FAILURE;
		goto end;
	}
	
	name = binutils_match(file_name, &status);
	
	if (name == NULL) {
		err = ERR_UNKNOWN_BINUTILS_WRAPPER;
		goto end;
	}
	
	if (status) {
		get_parent_path(app_filename, parent_directory, 1);
		
		executable = malloc(strlen(parent_directory) + strlen(PATHSEP_S) + strlen(name) + 1);
		
		if (executable == NULL) {
			err = ERR_MEM_ALLOC_FAILURE;
			goto end;
		}
		
		strcpy(executable, parent_directory);
		strcat(executable, PATHSEP_S);
		strcat(executable, name);
	} else {
		get_parent_path(app_filename, parent_directory, 2);
		file_name = basename(parent_directory);
		
		triplet = malloc(strlen(file_name) + 1);
		
		if (triplet == NULL) {
			err = ERR_MEM_ALLOC_FAILURE;
			goto end;
		}
		
		strcpy(triplet, file_name);
		
		get_parent_path(app_filename, parent_directory, 3);
		
		executable = malloc(strlen(parent_directory) + strlen(BIN_DIR) + strlen(PATHSEP_S) + strlen(triplet) + strlen(HYPHEN) + strlen(name) + 1);
		
		if (executable == NULL) {
			err = ERR_MEM_ALLOC_FAILURE;
			goto end;
		}
		
		strcpy(executable, parent_directory);
		strcat(executable, BIN_DIR);
		strcat(executable, PATHSEP_S);
		strcat(executable, triplet);
		strcat(executable, HYPHEN);
		strcat(executable, name);
	}
	
	if (execute_command(executable, argv) == -1) {
		err = ERR_EXECVE_FAILURE;
		goto end;
	}
	
	end:;
	
	free(triplet);
	free(executable);
	free(parent_directory);
	free(app_filename);
	
	if (err != ERR_SUCCESS) {
		fprintf(stderr, "fatal error: %s\n", obggcc_strerror(err));
		return EXIT_FAILURE;
	}
	
	return EXIT_SUCCESS;
	
}
