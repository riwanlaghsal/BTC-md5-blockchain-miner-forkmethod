//ldd: -lcrypto
#include <openssl/md5.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

int zeros(char *s, int n) {
  for (int i = 0; i < n; i++) {
    if (s[i] != '0') {
      return 0;
    }
  }
  return 1;
}

char hash[1 + 2*MD5_DIGEST_LENGTH] = {0};

char* md5hash (char *str) {
    unsigned char md5[MD5_DIGEST_LENGTH] = {0};
    MD5((unsigned char*)str, strlen(str), md5);
    for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        sprintf(hash + 2*i, "%02x", md5[i]);
    }
    return hash;
}

void bruteforce(int first, int step, int zero) {
  char str[20];
  char filename[50];
  int number = first;
  
  sprintf(filename, "found.%d", getpid());
  
  while (1) {
    sprintf(str, "%d", number);
    char *hash = md5hash(str);
    
    if (zeros(hash, zero)) {
      FILE *file = fopen(filename, "w");
      if (file != NULL) {
        fprintf(file, "%d\n", number);
        fclose(file);
      }
      exit(0);
    }
    number += step;
  }
}

int main (void) {
  pid_t pids[10];
  
  for (int i = 0; i < 10; i++) {
    pids[i] = fork();
    
    if (pids[i] < 0) { 
      perror("Erreur fork");
      exit(1);
    }
    if (pids[i] == 0) { 
      printf("Processus enfant %d (PID: %d) commence à chercher...\n", i, getpid());
      bruteforce(i, 10, 6);
      exit(0);
    }
  }
  
  char filename[50];
  int found = 0;

  while (!found) {
    for (int i = 0; i < 10; i++) {
      sprintf(filename, "found.%d", pids[i]);
      if (access(filename, F_OK) == 0) {
        printf("Nonce trouvé par le processus %d (PID: %d) !\n", i, pids[i]);
        found = 1;
        break;
      }
    }
    sleep(1);
  }
  
  for (int i = 0; i < 10; i++) {
    if (pids[i] > 0) {
      kill(pids[i], SIGKILL);
    }
  }
  
  FILE *file = fopen(filename, "r");
  
  if (file != NULL) {
    int nonce;
    fscanf(file, "%d", &nonce);
    fclose(file);
    printf("Nonce trouvé : %d\n", nonce);
    remove(file);
  }
  return 0;
}
