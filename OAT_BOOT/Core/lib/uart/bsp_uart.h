/*
 * @Author: qwqb233 qwqb.zhang@gmail.com
 * @Date: 2025-09-17 17:25:34
 * @LastEditors: qwqb233 qwqb.zhang@gmail.com
 * @LastEditTime: 2025-09-20 12:31:06
 * @FilePath: \OAT_BOOT\Core\lib\uart\bsp_uart.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef BSP_UART_H
#define BSP_UART_H

#define PCK_HEAD 0xAA
#define PCK_END 0x55

#include "queue/queue.h"
#include "main.h"

// 包头 有效数据长度 数据 校验和 包尾

void bsp_UARTInit(void);

// 数据发送和接收，按协议
/*
* @description: 按协议发送数据
* @param {UART_HandleTypeDef} *huart 串口句柄
* @param {uint8_t} *data 发送数据指针
* @param {uint16_t} len 发送数据长度
* @return {*}
*/
void bsp_UARTSendData(UART_HandleTypeDef *huart, uint8_t *data, uint16_t len);
/*
* @description: 按协议接收数据（阻塞方式）
* @param {UART_HandleTypeDef} *huart 串口句柄
* @param {uint8_t} *buffer 接收数据缓冲区指针
* @param {uint16_t} buffer_size 接收数据缓冲区大小
* @return {*}
*/
uint8_t bsp_UARTReceiveData(UART_HandleTypeDef *huart, uint8_t *buffer, uint16_t buffer_size);

// 包接收完成标志
extern uint8_t get_pck_complete_flag;
/*
* @description: 按协议接收数据（中断方式）
* @param {UART_HandleTypeDef} *huart 串口句柄
* @param {uint8_t} *buffer 接收数据缓冲区指针
* @param {uint16_t} buffer_size 接收数据缓冲区大小
* @return {*}
*/
uint8_t bsp_UARTReceiveData_IT(UART_HandleTypeDef *huart, uint8_t *buffer, uint16_t buffer_size);
extern Queue uart1_pkg_queue;
/*
* @description: 按协议接收数据（DMA方式）
* @param {UART_HandleTypeDef} *huart 串口句柄
* @param {uint8_t} *buffer 接收数据缓冲区指针
* @param {uint16_t} buffer_size 接收数据缓冲区大小
* @return {*}
*/
uint8_t bsp_UARTReceiveData_DMA(UART_HandleTypeDef *huart, uint32_t data_size);
// 发送接收辅助函数
uint8_t bsp_UART_CalculateChecksum(uint8_t *data, uint16_t len);



#endif /* BSP_UART_H */


