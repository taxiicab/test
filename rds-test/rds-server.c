// SPDX-License-Identifier: GPL-2.0
/*
 * Minimal RDS server: listen on an IPoIB address and accept one
 * connection.  Used to exercise the passive RDMA CM path in the RDS
 * lockdep test.
 */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#ifndef AF_RDS
#define AF_RDS 21
#endif

int main(int argc, char **argv)
{
	struct sockaddr_in addr = {
		.sin_family = AF_INET,
		.sin_port = htons(4000),
	};
	struct sockaddr_in peer;
	socklen_t plen = sizeof(peer);
	char buf[64];
	int s, c, n;

	if (argc > 1)
		inet_pton(AF_INET, argv[1], &addr.sin_addr);
	else
		inet_pton(AF_INET, "10.0.0.2", &addr.sin_addr);

	s = socket(AF_RDS, SOCK_SEQPACKET, 0);
	if (s < 0) {
		perror("socket");
		return 1;
	}
	if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		return 1;
	}
	if (listen(s, 1) < 0) {
		perror("listen");
		return 1;
	}
	printf("SERVER ready on %s\n", inet_ntoa(addr.sin_addr));
	fflush(stdout);

	c = accept(s, (struct sockaddr *)&peer, &plen);
	if (c < 0) {
		perror("accept");
		return 1;
	}
	printf("SERVER accepted from %s\n", inet_ntoa(peer.sin_addr));
	fflush(stdout);

	n = recv(c, buf, sizeof(buf), 0);
	printf("SERVER recv %d bytes\n", n);
	fflush(stdout);

	close(c);
	close(s);
	printf("SERVER done\n");
	fflush(stdout);
	return 0;
}
