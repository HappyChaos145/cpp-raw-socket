#include <iostream>
#include <unistd.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <poll.h>
#include <sys/time.h>
#include <cstring>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

uint16_t checksum (void *b, int len){
	uint16_t *buf = (uint16_t *)b;
	uint32_t sum = 0;

	while(len>1){
		sum += *buf++;
		len-=2;
	}
	if(len == 1){
		sum += *(uint8_t*)buf;
	}
	while(sum>>16){
		sum = (sum & 0xFFFF) + (sum>>16);
	}
	return (uint16_t)(~sum);
}



int main(int argc, char *argv[]){
	struct addrinfo *res = NULL;
	std::string domain = argv[1];
	double avg_time = 0;
	struct addrinfo hints;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;

	int socketfd = socket (AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if(socketfd < 0){
		perror("socket");
		return 1;
	}
	
	int status = getaddrinfo(domain.c_str(), NULL, &hints, &res);
	if (status != 0){
		fprintf(stderr, "getaddrinfo= %s\n", gai_strerror(status));
		return 1;
	}
	struct timeval start, end;
	char packet[64];
	char buffer[1024];
	memset(packet, 0 , sizeof(packet));
	struct icmphdr *icmp_hdr = (struct icmphdr *)packet;

	icmp_hdr->type = ICMP_ECHO;
	icmp_hdr->code = 0;
	icmp_hdr->un.echo.id = htons(getpid());


	for(int i = 1; i < 5; i++){
	icmp_hdr->un.echo.sequence = htons(i);
	icmp_hdr->checksum = 0;
	char *payload = packet + sizeof(struct icmphdr);
	memcpy(payload, "hello", 5);
	icmp_hdr->checksum = checksum(packet, sizeof(packet));

	gettimeofday(&start, NULL);	
	if(sendto(socketfd, packet, sizeof(packet), 0, res->ai_addr, res->ai_addrlen)<0){
		perror("sendto");
		freeaddrinfo(res);
		close(socketfd);
		return 1;
	}

	struct pollfd fds;
	fds.fd = socketfd;
	fds.events = POLLIN;
	int ret = poll(&fds, 1, 1000);

	if(ret == -1){
		perror("POLL Failed");
	}else if(ret == 0){
		perror("request time out.\n");
	}else{


	if(fds.revents & POLLIN){
		if(recvfrom(socketfd, buffer, sizeof(buffer), 0, NULL, NULL)<0){
				perror("recvfrom");
				freeaddrinfo(res);
				close(socketfd);
				return 1;
			}
	
		}
	}

	gettimeofday(&end, NULL);
	double elapsed_ms = (end.tv_sec - start.tv_sec)*1000.0 + (end.tv_usec - start.tv_usec)/1000.0;
	printf("Time Elapse: %.3f ms\n", elapsed_ms);
	avg_time += elapsed_ms;
	sleep(1);
	}

	printf("average time: %.3fms \n", avg_time/4);
	freeaddrinfo(res);
	close(socketfd);

	return 0;
}

