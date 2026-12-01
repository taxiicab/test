// SPDX-License-Identifier: GPL-2.0
/*
 * Minimal RDS client for the RDS lockdep test.
 *
 * 1. connect to the peer over the IB transport, so that the peer's
 *    passive CMA path runs cma_ib_req_handler() -> rds_conn_create() ->
 *    rds_trans_get_preferred() and records the handler_mutex ->
 *    rds_trans_sem order.
 * 2. bind a second socket to a local address that is not an RDS/IB
 *    device address, which makes rds_ib_laddr_check() fall back to
 *    rds_ib_laddr_check_cm() and create/destroy a probe cm_id while
 *    rds_trans_get_preferred() holds rds_trans_sem for reading.  On an
 *    unpatched kernel that takes handler_mutex under rds_trans_sem and
 *    lockdep reports the circular locking dependency.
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

static int make_socket(const char *local)
{
	struct sockaddr_in addr = {
		.sin_family = AF_INET,
		.sin_port = 0,
	};
	int s;

	inet_pton(AF_INET, local, &addr.sin_addr);
	s = socket(AF_RDS, SOCK_SEQPACKET, 0);
	if (s < 0) {
		perror("socket");
		return -1;
	}
	if (bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror("bind");
		close(s);
		return -1;
	}
	return s;
}

int main(int argc, char **argv)
{
	struct sockaddr_in peer = {
		.sin_family = AF_INET,
		.sin_port = htons(4000),
	};
	const char *local = argc > 1 ? argv[1] : "10.0.0.1";
	const char *server = argc > 2 ? argv[2] : "10.0.0.2";
	const char *probe = argc > 3 ? argv[3] : "192.168.9.1";
	int s, s2;

	inet_pton(AF_INET, server, &peer.sin_addr);

	s = make_socket(local);
	if (s < 0)
		return 1;

	if (connect(s, (struct sockaddr *)&peer, sizeof(peer)) < 0) {
		perror("connect");
		return 1;
	}
	printf("CLIENT connected to %s\n", server);
	fflush(stdout);

	if (send(s, "hello", 5, 0) < 0) {
		perror("send");
		return 1;
	}
	printf("CLIENT sent\n");
	fflush(stdout);

	sleep(2);

	/* Probe path: a local address that is not on an RDS/IB device. */
	printf("CLIENT probing %s\n", probe);
	fflush(stdout);
	s2 = make_socket(probe);
	if (s2 >= 0) {
		printf("CLIENT probe bind succeeded\n");
		fflush(stdout);
		close(s2);
	} else {
		printf("CLIENT probe bind failed (expected)\n");
		fflush(stdout);
	}

	sleep(2);
	close(s);
	printf("CLIENT done\n");
	fflush(stdout);
	return 0;
}
