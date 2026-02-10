
#ifndef MTDLOG_H
#define MTDLOG_H

#define NAND_OP_READ                    0x01UL
#define NAND_OP_WRITE                   0x04UL
#define NAND_OP_ERASE                   0x10UL
#define NAND_OP_MARK_BLOCK_BAD          0x20UL

typedef struct
{
       unsigned int op;   /* operation - see above */
       unsigned long long int address;   /* start location of operation */
       unsigned int length; /* size of operation */
       unsigned int retval; /* result of the operation */
       unsigned int begin;  /* start time in microseconds */
       unsigned int end;    /* finish time in microseconds */
       unsigned int pid;    /* process id */
} nand_op_entry_t;

#endif
