#include<stdio.h>
#include<string.h>
#include<ctype.h>
#include "headers.h"

#define LONGITUD_COMANDO 100

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps);
int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2);
void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup);
int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombre);
void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
              char *nombreantiguo, char *nombrenuevo);
int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, 
             EXT_DATOS *memdatos, char *nombre);
int Borrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           char *nombre,  FILE *fich);
int Copiar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
           EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
           EXT_DATOS *memdatos, char *nombreorigen, char *nombredestino,  FILE *fich);
void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich);
void GrabarByteMaps(EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
void GrabarDatos(EXT_DATOS *memdatos, FILE *fich);

int main()
{
	 char *comando[LONGITUD_COMANDO];
	 char *orden[LONGITUD_COMANDO];
	 char *argumento1[LONGITUD_COMANDO];
	 char *argumento2[LONGITUD_COMANDO];
	 
	 int i,j;
	 unsigned long int m;
     EXT_SIMPLE_SUPERBLOCK ext_superblock;
     EXT_BYTE_MAPS ext_bytemaps;
     EXT_BLQ_INODOS ext_blq_inodos;
     EXT_ENTRADA_DIR directorio[MAX_FICHEROS];
     EXT_DATOS memdatos[MAX_BLOQUES_DATOS];
     EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];
     int entradadir;
     int grabardatos;
     FILE *fent;
     
     // Lectura del fichero completo de una sola vez
     ///...
     
     fent = fopen("particion.bin","r+b");
     fread(&datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, fent);    
     
     
     memcpy(&ext_superblock,(EXT_SIMPLE_SUPERBLOCK *)&datosfich[0], SIZE_BLOQUE);
     memcpy(directorio, &datosfich[3], sizeof(directorio));
     memcpy(&ext_bytemaps,(EXT_BLQ_INODOS *)&datosfich[1], SIZE_BLOQUE);
     memcpy(&ext_blq_inodos,(EXT_BLQ_INODOS *)&datosfich[2], SIZE_BLOQUE);
     memcpy(&memdatos,(EXT_DATOS *)&datosfich[4],MAX_BLOQUES_DATOS*SIZE_BLOQUE);
     
     // Buce de tratamiento de comandos
     for (;;){
		 do {
		 printf (">> ");
		 fflush(stdin);
		 fgets(comando, LONGITUD_COMANDO, stdin);
		 } while (ComprobarComando(comando,orden,argumento1,argumento2) !=0);
	     if (strcmp(orden,"dir")==0) {
            Directorio(&directorio,&ext_blq_inodos);
            continue;
            }
         ///...
         // Escritura de metadatos en comandos rename, remove, copy     
         Grabarinodosydirectorio(&directorio,&ext_blq_inodos,fent);
         GrabarByteMaps(&ext_bytemaps,fent);
         GrabarSuperBloque(&ext_superblock,fent);
         if (grabardatos)
           GrabarDatos(&memdatos,fent);
         grabardatos = 0;
         //Si el comando es salir se habrán escrito todos los metadatos
         //faltan los datos y cerrar
         if (strcmp(orden,"salir")==0){
            GrabarDatos(&memdatos,fent);
            fclose(fent);
            return 0;
         }
     }
}

void LeeSuperBloque(EXT_SIMPLE_SUPERBLOCK *psup){
   printf("Inodos: %d\n", psup->s_inodes_count);
   printf("Bloques: %d\n", psup->s_blocks_count);
   printf("Inodos libres: %d\n", psup->s_free_inodes_count);
   printf("Bloques libres: %d\n", psup->s_free_blocks_count);
   printf("Primer bloque de datos: %d\n", psup->s_first_data_block);
   printf("Tamaño de bloque: %d\n", psup->s_block_size);
}

void GrabarSuperBloque(EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich){
   fseek(fich, 0, SEEK_SET);
   fwrite(ext_superblock, SIZE_BLOQUE, 1, fich);
}

void GrabarDatos(EXT_DATOS *memdatos, FILE *fich){
   fseek(fich, 0, SEEK_SET);
   fwrite(memdatos, SIZE_BLOQUE, MAX_BLOQUES_DATOS, fich);
}

void Grabarinodosydirectorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, FILE *fich){
   fseek(fich, 2 * SIZE_BLOQUE, SEEK_SET);
   fwrite(inodos, SIZE_BLOQUE, 1, fich);
   fseek(fich, 3 * SIZE_BLOQUE, SEEK_SET);
   fwrite(directorio, sizeof(EXT_ENTRADA_DIR), MAX_FICHEROS, fich);
}

void Printbytemaps(EXT_BYTE_MAPS *ext_bytemaps){
   printf("Inodos: ");
   for (int i = 0; i < MAX_INODOS; i++)
      printf("%d", ext_bytemaps->bmap_inodos[i]);
      
   printf("\nBloques: ");
   for (int b = 0; b < MAX_BLOQUES_PARTICION; b++)
      printf("%d", ext_bytemaps->bmap_bloques[b]);
   printf("\n");
}

int BuscaFich(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombre){
   for (int i = 0; i < MAX_FICHEROS; i++) {
      if (directorio[i].dir_inodo != NULL_INODO && strcmp(directorio[i].dir_nfich, nombre) == 0)
         return (int)directorio[i].dir_inodo;
   }
   return -1;
}

void Directorio(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos){
   for (int i = 0; i < MAX_FICHEROS; i++) {
      if (directorio[i].dir_inodo != NULL_INODO) {
         unsigned short ino = directorio[i].dir_inodo;
         unsigned int size = inodos->blq_inodos[ino].size_fichero;
         printf("%s\t%u\t%u\n", directorio[i].dir_nfich, ino, size);
      }
   }
}

int ComprobarComando(char *strcomando, char *orden, char *argumento1, char *argumento2){
   char buf[LONGITUD_COMANDO];
   strncpy(buf, strcomando, LONGITUD_COMANDO - 1);
   buf[LONGITUD_COMANDO - 1] = '\0';

   size_t len = strlen(buf);
   while (len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r'))
      buf[--len] = '\0';

   orden[0] = argumento1[0] = argumento2[0] = '\0';

   char *tok = strtok(buf, " \t");
   if (!tok) return -1;
   strncpy(orden, tok, LONGITUD_COMANDO - 1);

   tok = strtok(NULL, " \t");
   if (tok) strncpy(argumento1, tok, LONGITUD_COMANDO - 1);

   tok = strtok(NULL, " \t");
   if (tok) strncpy(argumento2, tok, LONGITUD_COMANDO - 1);

   //validar comandos


   //printf("\n");
   //return -1;  
}

int Renombrar(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, char *nombreantiguo, char *nombrenuevo){
   //buscar antiguo

   //comprobar si el nombre existe
   /*
   strncpy(directorio[idx].dir_nfich, nombrenuevo, LEN_NFICH - 1);
   directorio[idx].dir_nfich[LEN_NFICH - 1] = '\0';
   */
}

int Imprimir(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_DATOS *memdatos, char *nombre){
   int ino = BuscaFich(directorio, inodos, nombre);
   if (ino < 0) {
      printf("Error: fichero %s no encontrado\n", nombre);
      return -1;
   }
   EXT_SIMPLE_INODE *in = &inodos->blq_inodos[ino];
   unsigned int remaining = in->size_fichero;
   for (int b = 0; b < MAX_NUMS_BLOQUE_INODO && remaining > 0; b++) {
      if (in->i_nbloque[b] == NULL_BLOQUE) break;
      int abs_b = in->i_nbloque[b];
      int rel_b = abs_b - PRIM_BLOQUE_DATOS;
      unsigned int n = remaining > SIZE_BLOQUE ? SIZE_BLOQUE : remaining;
      fwrite(memdatos[rel_b].dato, 1, n, stdout);
      remaining -= n;
   }
   printf("\n");
   return 0;
}