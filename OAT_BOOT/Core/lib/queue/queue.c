/*
 * @Author: qwqb233 qwqb.zhang@gmail.com
 * @Date: 2025-09-19 10:19:33
 * @LastEditors: qwqb233 qwqb.zhang@gmail.com
 * @LastEditTime: 2025-09-20 10:46:37
 * @FilePath: \OAT_BOOT\Core\lib\queue\queue.c
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "queue.h"
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <string.h>

int Queue_isFull(Queue *q)
{
    if (q == NULL)
    {
        return -1; // 无效参数，直接返回
    }
    uint32_t next_head = q->head + q->info.typesize;
    if (next_head >= (uint32_t)q->buffer + q->info.length * q->info.typesize)
    {
        next_head = (uint32_t)q->buffer; // 环绕
    }
    return (next_head == q->tail);
}

int Queue_isEmpty(Queue *q)
{
    if (q == NULL)
    {
        return -1; // 无效参数，直接返回
    }
    return (q->head == q->tail);
}


uint8_t Queue_Init(Queue *q, void *buffer, int length, int typesize)
{
    if (q == NULL || buffer == NULL || length <= 0 || typesize <= 0)
    {
        return 1; // 无效参数，直接返回
    }

    q->info.typesize = typesize;
    q->info.length = length;
    q->buffer = buffer;
    q->head = (uint32_t)buffer;
    q->tail = (uint32_t)buffer;
    memset((void *)q->head, 0, q->info.typesize * q->info.length / 8); // 清空缓冲区
    return 0; // 成功
}

uint8_t Queue_Push(Queue *q, void *item)
{
    if (q == NULL || item == NULL)
    {
        return 1; // 无效参数，直接返回
    }

    uint32_t next_head = q->head + q->info.typesize / 8;
    if (next_head >= (uint32_t)q->buffer + q->info.length * q->info.typesize / 8)
    {
        next_head = (uint32_t)q->buffer; // 环绕
    }

    if (next_head == q->tail)
    {
        return 2; // 队列满，无法添加新元素
    }

    // 复制数据到队列
    memcpy((void *)q->head, item, q->info.typesize);
    
    q->head = next_head;
    return 0; // 成功
}

uint8_t Queue_Pop(Queue *q, void *item)
{
    if (q == NULL || item == NULL)
    {
        return 1; // 无效参数，直接返回
    }

    if (q->head == q->tail)
    {
        return 2; // 队列空，无法弹出元素
    }

    // 复制数据到 item
    memcpy(item, (void *)q->tail, q->info.typesize / 8);

    q->tail += q->info.typesize / 8;
    if (q->tail >= (uint32_t)q->buffer + q->info.length * q->info.typesize / 8)
    {
        q->tail = (uint32_t)q->buffer; // 环绕
    }

    return 0; // 成功
}
