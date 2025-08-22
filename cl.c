/*
 * Copyright (c) 2025 Jeff Armstrong <jeff@rainbow-100.com>
 * based on code
 * Copyright (c) 2024 Thorsten Otto
 * Copyright (c) 2023 joshua stein <jcs@jcs.org>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * The Software shall be used for Good, not Evil.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include "wi-fi.h"
#include "adaptrsc.h"

static char *ssid;
static char *key;

int wifi_scsi_id = WIFI_SCSI_ID_FINDING;
clock_t wifi_scan_started; 
struct wifi_network_entry wifi_scan_networks[10]; 

void usage(const char *prg)
{
	printf("WiFi-Dayna for BlueSCSI Command Line Utility\n");
	printf("\nUsage: %s <-f config_file> <-s ssid> <-k key>\n", prg);
	printf("\nWith no options, %s tries to find the config in\n", prg);
	printf("C:\\wifi_da.cfg and, failing that, /etc/wifi_da.cfg\n\n");
}

int load_config(const char *filename)
{
FILE *fp;
char line[256];
char *divide;
	
	if(filename == NULL) {
		fp = fopen("C:\\wifi_da.cfg", "r");
		if(fp == NULL)
			fp = fopen("/etc/wifi_da.cfg", "r");
	} else
		fp = fopen(filename, "r");
	
	if(fp == NULL) return 0;

	ssid = NULL;
	key = NULL;	
	
	while(fgets(line, 255, fp) != NULL) {
		divide = strchr(line, '\r');
		if(divide != NULL)
			*divide = '\0';
		divide = strchr(line, '\n');
		if(divide != NULL)
			*divide = '\0';
			
		if(*line != '#' && strlen(line) > 0) {
			divide = strchr(line, '=');
			if(divide != NULL) {
				*divide = '\0';
				divide++;
				
				if(strcmp(line, "SSID") == 0) {
					ssid = (char *)malloc(strlen(divide)+1);
					if(ssid != NULL)
						strcpy(ssid, divide);
				} else if(strcmp(line, "KEY") == 0) {
					key = (char *)malloc(strlen(divide)+1);
					if(key != NULL)
						strcpy(key, divide);
				} else {
					divide--;
					*divide = '=';
					fprintf(stderr, "ERROR: Unknown option '%s'\n", line); 
				}
			} else {
				fprintf(stderr, "ERROR: Mystery line '%s'\n", line);
			}
		}
	}

	return (ssid != NULL ? 1 : 0);
}

int main(int argc, char *argv[])
{
int ret;
struct wifi_join_request wjr;
struct wifi_network_entry current;
int connect_check_count;

const char *config_file;
int i;

	ret = 0;
	config_file = NULL;
	ssid = NULL;
	key = NULL;

	for(i=0; i<argc; i++) {
		if(strcmp(argv[i], "-f")==0) {
			i++;
			if(i<argc) config_file = argv[i];
		} else if(strcmp(argv[i], "-s") == 0) {
			i++;
			if(i<argc) ssid = argv[i];
		} else if(strcmp(argv[i], "-k") == 0) {
			i++;
			if(i<argc) key = argv[i];
		} else if(strcmp(argv[i], "-h") == 0) {
			usage(argv[0]);
			return 0;
		}
	}

	scsidrv_init(false);

	wifi_scsi_id = scsi_find_wifi();
	if(wifi_scsi_id == WIFI_SCSI_ID_NONE) {
		fprintf(stderr, "ERROR: No Dayna SCSI device found\n");
		return 254;
	}

	if(ssid != NULL || load_config(config_file) == 1) {
		printf("Connecting to %s...", ssid);
		fflush(stdout);
	
		memset(&wjr, 0, sizeof(struct wifi_join_request));
	
		strncpy(wjr.ssid, ssid, 63);
		
		if(key != NULL) {
			strncpy(wjr.key, key, 63);
		}
		
		if(scsi_wifi_join(wifi_scsi_id, &wjr)) {
			sleep(1);
			connect_check_count = 1;
			do {
				sleep(1);
				connect_check_count++;
			} while(connect_check_count < 10 && 
			        scsi_wifi_info(wifi_scsi_id, &current) && 
			        strlen(current.ssid) == 0);
			
			if(strcmp(current.ssid, ssid) == 0) {
				printf("Hell yeah!\n");
				ret = 0;
			} else {
				printf("Looks like I failed.\n");
				ret = 99;
			}
		} else {
			printf("Rejected (sigh).\n");
			ret = 100;
		}
		
	} else {
		fprintf(stderr, "ERROR: No SSID found.\n");
		ret = 255;
	}
	
	scsidrv_exit();
	
	return ret;
}
