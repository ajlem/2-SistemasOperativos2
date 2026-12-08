#include "bloques.h"
static int descriptor = 0;



/* --- NIVEL 11 semaforos --- */
#include "semaforo_mutex_posix.h"

static sem_t *mutex;
static unsigned int inside_sc = 0;

/*
Funciones propias del semáforo mutex, usadas con la finalidad
de que si cambiamos el semáforo unicamente deberiamos cambiar
semaforo_mutex_posix. Por otro lado, se usa inside_sc, para
evitar que se produzcan wait dos o más veces.
*/

void mi_waitSem() {
   if (!inside_sc) { // inside_sc==0, no se ha hecho ya un wait
      waitSem(mutex);
   }
   inside_sc++;
}

void mi_signalSem() {
   inside_sc--;
   if (!inside_sc) {
      signalSem(mutex);
   }
}

/* --- --- ---*/



/* ----------------------------------------------------------------
                  NIVEL 1 (+ semaforos lvl 11)
------------------------------------------------------------------- */

/**
 * Función para montar el dispositivo virtual
 * Se encarga de abrir el fichero ("disco") que se utilizará como dispositivo virtual.
 * 
 * @param camino: Ruta del fichero a abrir.
 * 
 * @return 
 * Descriptor del fichero si tiene éxito.
 * FALLO (-1) en caso de error
*/
int bmount(const char *camino){ 
   if (descriptor > 0){
      close(descriptor);
   }
   descriptor = open(camino, O_RDWR | O_CREAT, S_IRUSR | S_IWUSR);
   if (descriptor == -1){ //error
      fprintf(stderr, RED "bloques.c: Error en bmount()\n" RESET);
      return FALLO;
   }

   // --- ENTREGA3 SEMAFOROS ---
   if (!mutex){ // el semáforo es único en el sistema y sólo se ha de inicializar 1 vez (padre)
      mutex = initSem();
      if (mutex == SEM_FAILED)
      {
         return FALLO;
      }
   }
   // --- --- ---

   return descriptor;
}

/**
 * Función para desmontar el dispositivo virtual.
 * Llama a la función close() para liberar el descriptor de fichero.
 * 
 * @param
 * 
 * @return
 * - EXITO (0) si "disco" se ha cerrado correctamente.
 * - FALLO (-1) en caso de error.
 */
int bumount() { 
   descriptor = close(descriptor); // close() devuelve 0 en caso de éxito
   if (descriptor == -1){
      fprintf(stderr, RED "bloques.c: Error en bumount()\n" RESET);
      return FALLO;
   }

   // --- ENTREGA3 SEMAFOROS ---
   deleteSem();  // debemos eliminar el semáforo, puesto que ha de ser único
   // --- --- ---

   return EXITO;
}

/**
 * Función para escribir un bloque en el dispositivo virtual.
 * 
 * Escribe el contenido de un buffer de memoria en el bloque físico especificado
 * por 'nbloque' dentro del dispositivo virtual. Primero posiciona el puntero
 * del fichero en el offset correspondiente (calculado como nbloque * BLOCKSIZE)
 * utilizando lseek(). Luego, utiliza write() para volcar el contenido del
 * buffer en esa posición.
 * 
 * @param nbloque: Número del bloque físico donde se escribirá.
 * @param buf: Puntero al buffer de memoria que contiene los datos a escribir.
 * 
 * @return 
 * El número de bytes escritos (BLOCKSIZE) si ha funcionado.
 * FALLO (-1) si ocurre un error.
 */
int bwrite(unsigned int nbloque, const void *buf){ 
   off_t offset = nbloque * BLOCKSIZE;  //Desplazamiento en el dispositivo virtual
   if (lseek(descriptor, offset, SEEK_SET) == FALLO){
      fprintf(stderr, RED "bloques.c: Error al posicionar el puntero [lseek()] en bwrite()\n" RESET);
      return FALLO;
   }
   //Escribimos el contenido del buf
   size_t bytes_escritos = write(descriptor, buf, BLOCKSIZE); //recuerda que write devuelve el número de bytes escritos
   if (bytes_escritos == -1){
      fprintf(stderr, RED "bloques.c: Error al escribir el contenido del buffer en bwrite()\n" RESET);
      return FALLO;
   }

   if (bytes_escritos != BLOCKSIZE){
      fprintf(stderr, RED "bloques.c: Error: los bytes escritos no coinciden con BLOCKSIZE, en bwrite()\n" RESET);
      return FALLO;
   }

   return bytes_escritos;
}

/**
 * Función para leer un bloque del dispositivo virtual.
 * 
 * Lee el contenido del bloque físico especificado por 'nbloque' y lo almacena
 * en el buffer de memoria apuntado por 'buf'. Primero posiciona el puntero
 * del fichero en el offset correspondiente (calculado como nbloque * BLOCKSIZE)
 * utilizando lseek(). Luego, utiliza read() para leer el contenido del bloque
 * en el buffer.
 * 
 * @param nbloque: Número del bloque físico a leer.
 * @param buf: Puntero al buffer de memoria donde se almacenará el contenido leído.
 * 
 * @return
 * El número de bytes leídos (BLOCKSIZE) si ha funcionado.
 * FALLO (-1) si ocurre un error.
 */
int bread(unsigned int nbloque, void *buf) { 
   off_t offset = nbloque * BLOCKSIZE;  //Desplazamiento en el dispositivo virtual
   if (lseek(descriptor, offset, SEEK_SET) == FALLO){ //Nos posicionamos en el dispositivo virtual, desplazando una distancia (offset)  y desde el inicio
      fprintf(stderr, RED "bloques.c: Error al posicionar el puntero [lseek()] en bread()\n" RESET);
      return FALLO;
   }
   //Leemos el contenido del buf
   size_t bytes_leidos = read(descriptor, buf, BLOCKSIZE); 
   if (bytes_leidos == -1){
      fprintf(stderr, RED "bloques.c: Error al leer el contenido del bloque en bread()\n" RESET);
      return FALLO;
   }
   // Verificamos si se leyó el bloque completo ("si ha ido bien, será BLOCKSIZE")
   if (bytes_leidos != BLOCKSIZE){ 
      fprintf(stderr, RED "bloques.c: Error: los bytes leídos no coinciden con BLOCKSIZE, en bread()\n" RESET);
      return FALLO;
   }

   return bytes_leidos;
}
