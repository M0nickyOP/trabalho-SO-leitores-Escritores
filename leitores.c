#include <errno.h>
#include  <stdio.h>
#include <stdlib.h>
#include <semaphore.h>
#include <pthread.h>
 #include <unistd.h>
#include <string.h>
#define NUM_LEITORES 5
#define NUM_ESCRITORES 2
#define CICLOS 3
#define INTERVALO_LINHA_US 400000 //intervalo entre as mensagens na tela (0,4 s)

sem_t sem_recurso; //semaforo para controlar o acesso de escrita
sem_t mutex; //semaforo para proteger o contador de leitores
sem_t catraca;                 // global

int contador_leitores = 0;

void *escritor(void *arg){
    int id = *(int *)arg;
    int ciclo;

    for(ciclo = 0; ciclo < CICLOS; ciclo++){
        while (sem_wait(&catraca) != 0) {
            if (errno == EINTR) continue;
            perror("sem_wait");
            return NULL;
        }
        //espera por permissao para escreverr
        while (sem_wait(&sem_recurso) != 0) {
            if (errno == EINTR) continue;
            perror("sem_wait");
            return NULL;
        }

        //pausa curta para a mensagem aparecer depois da mensagem anterior
        usleep(INTERVALO_LINHA_US);

        printf("Escritor %d escrevendo\n", id);
        fflush(stdout); //mostra a mensagem na hora, sem esperar o buffer encher
        //realiza a escrita
        sleep(2);
        printf("Escritor %d terminou de escrever no recurso \n", id);
        fflush(stdout);
        //pausa curta para a proxima mensagem aparecer sozinha, uma por vez
        usleep(INTERVALO_LINHA_US);

        //libera o recurso para leitores ou escrita
        if (sem_post(&sem_recurso) != 0) {
            perror("sem_post");
            return NULL;
        }
        if (sem_post(&catraca) != 0) {
            perror("sem_post");
            return NULL;
        }
        sleep(1);
      
    }
    return NULL;
}

void *leitor(void *arg){
    int id = *(int*)arg;
    int ciclo;

    for(ciclo = 0; ciclo < CICLOS; ciclo++){
        while (sem_wait(&catraca) != 0) {
            if (errno == EINTR) continue;
            perror("sem_wait");
            return NULL;
        }
        if (sem_post(&catraca) != 0) {
            perror("sem_post");
            return NULL;
        }
        //protege o contador de leitores
        while (sem_wait(&mutex) != 0) {
            if (errno == EINTR) continue;
            perror("sem_wait");
            return NULL;
        }
        contador_leitores++;
        //se for o primeiro leitor, espera por permissão para ler
        if(contador_leitores == 1){
            while (sem_wait(&sem_recurso) != 0) {
                if (errno == EINTR) continue;
                perror("sem_wait");
                return NULL;
            }
        }
        if (sem_post(&mutex) != 0) {
            perror("sem_post");
            return NULL;
        }
        //cada leitor espera um pouco mais que o anterior para as mensagens
        //aparecerem uma por vez (leitor 0 na hora, leitor 1 em 0,4 s, ...)
        if (id > 0) {
            usleep((useconds_t)id * INTERVALO_LINHA_US);
        }
        printf("Leitor %d lendo o recurso. \n",id);
        fflush(stdout); //mostra a mensagem na hora, sem esperar o buffer encher

        //realiza a leitura
        sleep(2);

        printf("leitor %d terminou de ler o recurso.\n",id);
        fflush(stdout);
        //protege o contadot de leitores
        while (sem_wait(&mutex) != 0) {
            if (errno == EINTR) continue;
            perror("sem_wait");
            return NULL;
        }
        contador_leitores--; //ultimo leitor libera
        //se for o ultimo leitor, libera o recurso para escrita ou leitura
        if(contador_leitores ==0){
            if (sem_post(&sem_recurso) != 0) {
                perror("sem_post");
                return NULL;
            }
        }
        if (sem_post(&mutex) != 0) {
            perror("sem_post");
            return NULL;
        }
        sleep(1);
    }
    return NULL;
}

int main(){

    pthread_t tid_leitores[NUM_LEITORES], tid_escritores[NUM_ESCRITORES];
    int ids_leitores[NUM_LEITORES], ids_escritores[NUM_ESCRITORES];
    int i;
    int rc;

    //inicializa os semaforos
    if (sem_init(&sem_recurso,0,1) != 0) {
        perror("sem_init");
        return 1;
    }
    if (sem_init(&mutex,0,1) != 0) {
        perror("sem_init");
        return 1;
    }
    if (sem_init(&catraca,0,1) != 0) {
        perror("sem_init");
        return 1;
    }

    //cria as threads
    for ( i = 0; i < NUM_ESCRITORES; i++){
        ids_escritores[i] = i;
        rc = pthread_create(&tid_escritores[i], NULL,escritor,&ids_escritores[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(rc));
            return 1;
        }

    }
    for(i = 0; i < NUM_LEITORES; i++){
        ids_leitores[i] = i;
        rc = pthread_create(&tid_leitores[i],NULL,leitor,&ids_leitores[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(rc));
            return 1;
        }
    }

    //espera as threads terminarem
    for(i = 0; i < NUM_ESCRITORES; i++){
        rc = pthread_join(tid_escritores[i],NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join: %s\n", strerror(rc));
        }
    }
    for(i = 0; i < NUM_LEITORES; i++){
        rc = pthread_join(tid_leitores[i],NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join: %s\n", strerror(rc));
        }
    }

    if (sem_destroy(&sem_recurso) != 0) {
        perror("sem_destroy");
    }
    if (sem_destroy(&mutex) != 0) {
        perror("sem_destroy");
    }
    if (sem_destroy(&catraca) != 0) {
        perror("sem_destroy");
    }

    return 0;
}


