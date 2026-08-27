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

int requestline_serializer(struct httpreq* req, char* reqline) {
	int n, i, j; 
	char *str, *token, *saveptr;
	n = strlen(reqline);
	// Checking that the request line ends with CRLF and is not above 8000 octets
	if (reqline[n] != '\n' || reqline[n-1] != '\r' || n > 8000) return -1;

	// Checking for exactly 2 spaces	
	for (int i = 0; i <= n; i++) {
		if (reqline[i]==' ') j++;
	}
	if (j != 2) return -1;

	// Checking the method
	token = strtok_r(reqline, " ", &saveptr);
	if ((req->mthd = checkmthd(token)) == -1) return -1;

	// Checking the URI
	token = strtok_r(NULL, " ", &saveptr);

	// Checking the version (Only supports version 1)
	token = strtok_r(NULL, " ", &saveptr);
	if (strcmp(token, "HTTP/1.1") == 0 || strcmp(token, "HTTP/1.0") == 0) req->version = HTTP1;
	else return -1;

	// Checking to make sure there were only 3 components in the requestlinek
	token = strtok_r(NULL, " ", &saveptr);
	if (token) return -1;

	return 0;
}

int main(int argc, char* argv[]) {
}
