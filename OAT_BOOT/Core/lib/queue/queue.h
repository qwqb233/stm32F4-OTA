/*
 * @Author: qwqb233 qwqb.zhang@gmail.com
 * @Date: 2025-09-19 10:19:38
 * @LastEditors: qwqb233 qwqb.zhang@gmail.com
 * @LastEditTime: 2025-09-20 10:13:06
 * @FilePath: \OAT_BOOT\Core\lib\queue\queue.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef __QUEUE_H
#define __QUEUE_H

#include <stdint.h>

typedef struct
{
    uint32_t head;
    uint32_t tail;
    void * buffer;
    union
    {
        struct
        {
            uint16_t length;
            uint16_t typesize;
        };
        uint32_t _info;
    }info;
} Queue;

/*
* @description: 检查队列是否已满
* @param {Queue} *q 队列指针
* @return {int} 1表示已满，0表示未满, -1表示错误
*/
int Queue_isFull(Queue *q);
/*
* @description: 检查队列是否为空
* @param {Queue} *q 队列指针
* @return {int} 1表示为空，0表示未空, -1表示错误
*/
int Queue_isEmpty(Queue *q);

/*
* @description: 初始化队列
* @param {Queue} *q 队列指针
* @param {void} *buffer 队列缓冲区指针
* @param {int} length 队列长度（元素个数）
* @param {int} typesize 队列元素大小
* @return {uint8_t} 0表示成功，1表示失败
*/
uint8_t Queue_Init(Queue *q, void *buffer, int length, int typesize);
/*
* @description: 向队列中添加元素
* @param {Queue} *q 队列指针
* @param {void} *item 待添加元素指针
* @return {uint8_t} 0表示成功，1表示失败，2表示队列满
*/
uint8_t Queue_Push(Queue *q, void *item);
/*
* @description: 弹出队列中的元素
* @param {Queue} *q 队列指针
* @param {void} *item 存储弹出元素的指针
* @return {uint8_t} 0表示成功，1表示失败，2表示队列空
*/
uint8_t Queue_Pop(Queue *q, void *item);

#endif // __QUEUE_H
