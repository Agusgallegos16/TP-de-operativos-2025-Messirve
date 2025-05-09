#include "serializar.h"

//================= Funciones para PCB =====================

// t_pcb* deserializar_pcb(t_buffer* buffer) {
//     t_pcb* pcb = malloc(sizeof(t_pcb));

//     buffer_read(buffer, &(pcb->pid), sizeof(uint32_t));
//     buffer_read(buffer, &(pcb->programCounter), sizeof(uint32_t));

//     return pcb;
// }


t_pcb *deserializar_pcb(t_buffer *buffer) {
    t_pcb *pcb = malloc(sizeof(t_pcb));

    buffer_read(buffer, &(pcb->pid), sizeof(uint32_t));
    buffer_read(buffer, &(pcb->programCounter), sizeof(uint32_t));

    return pcb;
}

void serializar_pcb(t_buffer *buffer, t_pcb *pcb, uint32_t *size) {
    // Calculamos el tamaño total que se va a serializar
    *size = sizeof(uint32_t) * 2;

    // Reservamos memoria suficiente en el stream del buffer
    buffer->stream = realloc(buffer->stream, buffer->size + *size);

    // Copiamos los campos al buffer
    buffer_add(buffer, &(pcb->pid), sizeof(uint32_t));
    buffer_add(buffer, &(pcb->programCounter), sizeof(uint32_t));
}




