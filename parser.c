#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

struct media_type {
	char* type;
	char* subtype;
};

typedef enum {
	GET,
	HEAD,
	POST,
	PUT,
	DELETE,
	CONNECT,
	OPTIONS,
	TRACE
} http_req_mthd;

typedef enum {
	HTTP1,
	HTTP2,
	HTTP3
} http_version;

struct httpreq {
	char path[1024];
	http_req_mthd mthd;
	http_version version;
};

int checkmthd(char* mthd) {
	if (mthd == NULL) return -1;
	int n = strlen(mthd);
	switch (n) {
		case 3:
			if (strcmp("GET", mthd) == 0) return GET;
			else if(strcmp("PUT", mthd) == 0) return PUT;
			else return -1;
		case 4:
			if (strcmp("HEAD", mthd) == 0) return HEAD;
			if (strcmp("POST", mthd) == 0) return POST;
			else return -1;
		case 5:
			if (strcmp("TRACE", mthd) == 0) return TRACE;
		case 6:
			if (strcmp("DELETE", mthd) == 0) return DELETE;
		case 7:
			if (strcmp("CONNECT", mthd) == 0) return CONNECT;
			if (strcmp("OPTIONS", mthd) == 0) return OPTIONS;
			else return -1;

		default: return -1;
	}
}

int uri_serializer(char* uri) {
	// Malformed URI
	if (uri == NULL || *uri == '\0') { puts("NULL URI"); return -1; }
	char* i, *j, *endptr;
	i = strchr(uri, '?');
	if (i) *i = '\0';
	j = strchr(uri, '#');
	if (j) *j = '\0';

	// Decoding the URI
	char dec[10240];
	if (!getcwd(dec, 1024)) {
		perror("getcwd");
		return -1;
	}
	int k = strlen(dec), val, wd = k;
	char hold[3];
	hold[2] = '\0';
	while (*uri != '\0') {
		if (*uri == '%') {
			if (*(uri+1) != '\0' && *(uri+2) != '\0') {
				uri++;
				hold[0] = *(uri++); hold[1] = *(uri++);
				if (strcmp(hold, "00")) { puts("%00 in the URI"); return -1; }

				// Converting to a int value
				errno = 0;
				val = strtol(hold, &endptr, 16);
				if (errno == ERANGE) { puts("Out of range conversion"); return -1;}
				if (hold == endptr) { puts("Invalid conversion"); return -1; }
				if (*endptr != '\0') { puts("Invalid conversion"); return -1; }
				dec[k++] = (char) val;
			} else { puts("Conversion out of bounds"); return -1; }
		} else dec[k++] = *(uri++);
	}
	dec[k] = '\0';

	// Getting the real path of the file
	char real[10240];
	if (!realpath(dec, real)) {
		if (errno == ENOENT) { puts("Missing file"); return -1; }
	}
	if (strncmp(real, dec, wd)) { puts("Out of directory"); return -1; }

	return 0;
}

int requestline_serializer(struct httpreq* req, char* reqline) {
	int n, i, j; 
	char *str, *token, *saveptr;
	n = strlen(reqline);
	// Checking that the request line ends with CRLF and is not above 8000 octets
	if (reqline[n-1] != '\n' || reqline[n-2] != '\r' || n > 8000) {
		printf("Missing CRLF\n");
		return -1;
	}

	// Checking for exactly 2 spaces	
	for (i = 0, j = 0; i <= n; i++) {
		if (reqline[i]==' ') j++;
	}
	if (j != 2) {
		printf("Request incomplete\n");
		return -1;
	}

	// Checking the method
	token = strtok_r(reqline, " ", &saveptr);
	if ((req->mthd = checkmthd(token)) == -1) {
		printf("Bad method\n");
		return -1;
	}

	// Checking the URI
	token = strtok_r(NULL, " ", &saveptr);
	if (uri_serializer(token) == -1) {
		printf("Bad URI\n");
		return -1;
	}
	memcpy(req->path, token, strlen(token) + 1);

	// Checking the version (Only supports version 1)
	token = strtok_r(NULL, " ", &saveptr);
	if (strcmp(token, "HTTP/1.1\r\n") == 0 || strcmp(token, "HTTP/1.0\r\n") == 0) req->version = HTTP1;
	else {
		printf("Unsupported version\n");
		return -1;
	}

	// Checking to make sure there were only 3 components in the requestlinek
	token = strtok_r(NULL, " ", &saveptr);
	if (token) {
		printf("Request too long\n");
		return -1;
	}

	return 0;
}

int main(int argc, char* argv[]) {
	if (argc != 2) {
		fprintf(stderr, "Usage: ./out requestline\n");
		exit(1);
	}

	struct httpreq req;
	if (requestline_serializer(&req, argv[1]) == -1) {
		fprintf(stderr, "There was a problem parsing the request line\n");
		exit(1);
	}

	printf("Method: %d\n", req.mthd);
	printf("Path: %s\n", req.path);
	printf("Version: %d\n", req.version);
}
