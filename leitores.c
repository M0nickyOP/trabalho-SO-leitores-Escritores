#include  <stdio.h>
#include <stdlib.h>
#include <semaphore.h>
#include <pthread.h>
 #include <unistd.h>
#define NUM_LEITORES 5
#define NUM_ESCRITORES 2

sem_t sem_recurso; //semaforo para controlar o acesso de escrita
sem_t mutex; //semaforo para proteger o contador de leitores
sem_t catraca;                 // global

int contador_leitores = 0;

void *escritor(int *arg){
    int id = *(int *)arg;

    while(1){
        sem_wait(&catraca);
        //espera por permissao para escreverr
        sem_wait(&sem_recurso);

        printf("Escritor %d escrevendo\n", id);
        //realiza a escrita
        sleep(2);
        printf("Escritor %d terminou de escrever no recurso \n", id);

        //libera o recurso para leitores ou escrita
        sem_post(&sem_recurso);
        sem_post(&catraca);
        sleep(1);
      
    }
    return NULL;
}

void *leitor(int *arg){
    int id = *(int*)arg;

    while(1){
        sem_wait(&catraca);
        sem_post(&catraca);  
        //protege o contador de leitores
        sem_wait(&mutex);
        contador_leitores++;
        //se for o primeiro leitor, espera por permissão para ler
        if(contador_leitores == 1){
            sem_wait(&sem_recurso);
        }
        sem_post(&mutex);
        printf("Leitor %d lendo o recurso. \n",id);

        //realiza a leitura
        sleep(2);

        printf("leitor %d terminou de ler o recurso.\n",id);
        //protege o contadot de leitores
        sem_wait(&mutex);
        contador_leitores--; //ultimo leitor libera
        //se for o ultimo leitor, libera o recurso para escrita ou leitura
        if(contador_leitores ==0){
            sem_post(&sem_recurso);
        }
        sem_post(&mutex);
        sleep(1);
    }
    return NULL;
}

int main(){

    pthread_t tid_leitores[NUM_LEITORES], tid_escritores[NUM_ESCRITORES];
    int ids_leitores[NUM_LEITORES], ids_escritores[NUM_ESCRITORES];
    int i;

    //inicializa os semaforos
    sem_init(&sem_recurso,0,1);
    sem_init(&mutex,0,1);
    sem_init(&catraca,0,1);

    //cria as threads
    for ( i = 0; i < NUM_ESCRITORES; i++){
        ids_escritores[i] = i;
        pthread_create(&tid_escritores[i], NULL,escritor,&ids_escritores[i]);

    }
    for(i = 0; i < NUM_LEITORES; i++){
        ids_leitores[i] = i;
        pthread_create(&tid_leitores[i],NULL,leitor,&ids_leitores[i]);
    }

    //espera as threads terminarem
    for(i = 0; i < NUM_ESCRITORES; i++){
        pthread_join(tid_escritores[i],NULL);
    }
    for(i = 0; i < NUM_LEITORES; i++){
        pthread_join(tid_leitores[i],NULL);
    }

    sem_destroy(&sem_recurso);
    sem_destroy(&mutex);
    sem_destroy(&catraca);

    return 0;
}


