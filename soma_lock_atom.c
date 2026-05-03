#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

long int soma = 0; //variavel compartilhada entre as threads
long int proximo = 1000; //proximo multiplo a ser tratado

pthread_mutex_t mutex; //variavel de lock para exclusao mutua
pthread_cond_t cond;   //variavel de sincronizacao

int bloqueado = 0; //controla quando as threads devem parar

//funcao executada pelas threads
void *ExecutaTarefa (void *arg) {
  int id = *(int *) arg;
  printf("Thread : %d esta executando...\n", id);

  for (int i=0; i<100000; i++) {
     //--entrada na SC
     pthread_mutex_lock(&mutex);

     //espera se estiver bloqueado
     while (bloqueado == 1) {
        pthread_cond_wait(&cond, &mutex);
     }

     //--SC (seção critica)
     soma++; //incrementa a variavel compartilhada

     //verifica se atingiu exatamente o proximo multiplo
     if (soma == proximo) {
        bloqueado = 1; //bloqueia as threads de soma
        pthread_cond_signal(&cond); //acorda a thread Extra
     }

     //--saida da SC
     pthread_mutex_unlock(&mutex);
  }
  printf("Thread : %d terminou!\n", id);
  pthread_exit(NULL);
}

//funcao executada pela thread de log
void *extra (void *args) {
  printf("Extra : esta executando...\n");

  while (1) {
     pthread_mutex_lock(&mutex);

     //espera ser sinalizada
     while (bloqueado == 0) {
        pthread_cond_wait(&cond, &mutex);
     }

     //imprime o valor atual da soma
     printf("soma = %ld\n", soma);

     //atualiza o proximo multiplo
     proximo += 1000;

     //libera as threads de soma
     bloqueado = 0;
     pthread_cond_broadcast(&cond);

     //condicao de parada
     if (soma >= 100000) {
        pthread_mutex_unlock(&mutex);
        break;
     }

     pthread_mutex_unlock(&mutex);
  }

  printf("Extra : terminou!\n");
  pthread_exit(NULL);
}

//fluxo principal
int main(int argc, char *argv[]) {
   pthread_t *tid; //identificadores das threads no sistema
   int nthreads; //qtde de threads (passada linha de comando)

   //--le e avalia os parametros de entrada
   if(argc<2) {
      printf("Digite: %s <numero de threads>\n", argv[0]);
      return 1;
   }
   nthreads = atoi(argv[1]);
   int id[nthreads];

   //--aloca as estruturas
   tid = (pthread_t*) malloc(sizeof(pthread_t)*(nthreads+1));
   if(tid==NULL) {puts("ERRO--malloc"); return 2;}

   //--inicilaiza o mutex (lock de exclusao mutua)
   pthread_mutex_init(&mutex, NULL);
   pthread_cond_init(&cond, NULL);

   //--cria as threads
   for(int t=0; t<nthreads; t++) {
     id[t] = t;
     if (pthread_create(&tid[t], NULL, ExecutaTarefa, &id[t])) {
       printf("--ERRO: pthread_create()\n"); exit(-1);
     }
   }

   //--cria thread de log
   if (pthread_create(&tid[nthreads], NULL, extra, NULL)) {
      printf("--ERRO: pthread_create()\n"); exit(-1);
   }

   //--espera todas as threads terminarem
   for (int t=0; t<nthreads+1; t++) {
     if (pthread_join(tid[t], NULL)) {
         printf("--ERRO: pthread_join() \n"); exit(-1);
     }
   }

   //--finaliza o mutex
   pthread_mutex_destroy(&mutex);
   pthread_cond_destroy(&cond);

   printf("Valor de 'soma' = %ld\n", soma);

   return 0;
}
