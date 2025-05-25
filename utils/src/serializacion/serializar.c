#include "serializar.h"

//================= Funciones para PCB =====================

t_pcb *deserializar_pcb(t_buffer *buffer) {
    t_pcb *pcb = malloc(sizeof(t_pcb));

    buffer_read(buffer, &(pcb->pid), sizeof(uint32_t));
    buffer_read(buffer, &(pcb->programCounter), sizeof(uint32_t));

    return pcb;
}

t_buffer* serializar_pcb(t_pcb *pcb) {

    t_buffer* buffer = buffer_create();

    buffer_add(buffer, &(pcb->pid), sizeof(uint32_t));
    buffer_add(buffer, &(pcb->programCounter), sizeof(uint32_t));

    return buffer;
}




