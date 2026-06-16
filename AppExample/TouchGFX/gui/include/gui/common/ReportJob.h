#ifndef REPORT_JOB_H
#define REPORT_JOB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum
{
    REPORT_IDLE = 0,
    REPORT_BUSY = 1,
    REPORT_DONE_OK = 2,
    REPORT_DONE_FAIL = 3
};

/**
 * Solicita a geracao do relatorio HTML (chamado pela GUI). Copia os parametros
 * e marca o job como ocupado. Ignorado se ja houver um job em andamento.
 */
void reportJob_request(const int16_t* temps, uint8_t mask,
                       const char* filename, const char* client,
                       const char* location, const char* op,
                       const int16_t* history, const uint32_t* histTime,
                       uint8_t histCols);

/** Estado atual (REPORT_IDLE/BUSY/DONE_OK/DONE_FAIL). */
int reportJob_state(void);

/** Confirma o resultado e volta ao estado IDLE (chamado pela GUI). */
void reportJob_ack(void);

/** Processa o job pendente. Chamar de uma task de fundo (defaultTask). */
void reportJob_process(void);

#ifdef __cplusplus
}
#endif

#endif /* REPORT_JOB_H */
