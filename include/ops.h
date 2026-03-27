#ifndef OPS_H
#define OPS_H

int ls (struct newfs *fs, char *filename);

int cat (struct newfs *fs, char *filename);

int echo (struct newfs *fs, char *filename , char *content);

#endif