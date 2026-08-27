#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>

#define MY_PORT "8080"
#define BACKLOG 10

int main(int argc, char* argv[]) {
	int rv, yes=1, sockfd, newfd;
	struct addrinfo *p, hints, *servinfo;

	struct sockaddr_in their_addr;
	socklen_t sock_size;
	

	memset(&hints, 0, sizeof hints);
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	if ((rv = getaddrinfo(NULL, MY_PORT, &hints, &servinfo)) != 0) {
		fprintf(stderr, "server: gai: %s", gai_strerror(rv));
		exit(1);
	}

	for (p = servinfo; p != NULL; p = p->ai_next) {
		if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1) {
			perror("server: socket");
			continue;
		}

		if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) == -1) {
			perror("server: setsockopt");
			exit(1);
		}

		if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
			close(sockfd);
			perror("server: bind");
			continue;
		}

		break;
	}

	freeaddrinfo(servinfo);

	if (p == NULL) {
		fprintf(stderr, "server: failed to bind");
		exit(1);
	}

	if (listen(sockfd, BACKLOG) == -1) {
		close(sockfd);
		perror("server: listend");
		exit(1);
	}

	printf("listening on port %s...\n", MY_PORT);

	if ((newfd = accept(sockfd, (struct sockaddr*)&their_addr, &sock_size)) == -1) {
		close(sockfd);
		perror("server: accept");
		exit(1);
	}

	char buf[4096];
	size_t len;
	if ((len = recv(newfd, buf, 4095, 0)) == -1) {
		close(sockfd);
		perror("server: recv");
		exit(1);
	}

	buf[4095] = '\0';
	printf("Request: \n%s\n", buf);

	char* response = "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n Hello";
	if (send(newfd, response, strlen(response)+1, 0) == -1) {
		close(sockfd);
		perror("server: send");
		exit(1);
	}

	sleep(30);
	close(sockfd);
	return 0;
}
