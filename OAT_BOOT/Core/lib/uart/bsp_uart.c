/*
 * @Author: qwqb233 qwqb.zhang@gmail.com
 * @Date: 2025-09-17 17:25:27
 * @LastEditors: qwqb233 qwqb.zhang@gmail.com
 * @LastEditTime: 2025-09-20 12:26:34
 * @FilePath: \OAT_BOOT\Core\lib\uart\bsp_uart.c
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "uart/bsp_uart.h"
#include "queue/queue.h"
#include "main.h"
#include "stm32f4xx_hal_uart.h"
#include "usart.h"
#include <string.h>

#define PACK_MAX_SIZE 128
#define QUEUE_SIZE 10

Queue uart1_pkg_queue = {0};
// 静态池，交由队列管理
uint8_t uart1_pkg_buffer[PACK_MAX_SIZE * QUEUE_SIZE / 8] = {0};
// 需要接收的数据长度
uint32_t uart1_expected_data_length = 0;

uint8_t get_pck_complete_flag = 0;

void __request_for_data(UART_HandleTypeDef * huart)
{
    // 发送握手信息，让对方开始发送数据
    bsp_UARTSendData(huart, (uint8_t *)"GET", sizeof("GET"));
}

void __send_err_data(UART_HandleTypeDef * huart, const char * err_msg)
{
    // 发送错误信息，让对方重新发送数据
    bsp_UARTSendData(huart, (uint8_t *)err_msg, strlen(err_msg));
}

void bsp_UARTInit(void)
{
    // 初始化串口1,不自动生成要自己实现
    // MX_USART1_UART_Init();
    // 初始化队列
    Queue_Init(&uart1_pkg_queue, uart1_pkg_buffer, QUEUE_SIZE, PACK_MAX_SIZE); // 初始化队列
}

uint8_t bsp_UART_CalculateChecksum(uint8_t *data, uint16_t len)
{
    uint8_t checksum = 0;
    for (uint16_t i = 0; i < len; i++)
    {
        checksum += data[i]; // 简单的加法校验
    }
    return checksum;
}

/*
* @description: 按协议发送数据
* @param {UART_HandleTypeDef} *huart 串口句柄
* @param {uint8_t} *data 发送数据指针
* @param {uint16_t} len 发送数据长度
* @return {*}
*/
void bsp_UARTSendData(UART_HandleTypeDef *huart, uint8_t *data, uint16_t len)
{
    if (huart == NULL || data == NULL || len == 0)
    {
        return; // 无效参数，直接返回
    }

    uint8_t packet[len + 4]; // 包头 有效数据长度 数据 校验和 包尾
    packet[0] = PCK_HEAD;
    packet[1] = len;
    
    uint8_t checkbit = bsp_UART_CalculateChecksum(data, len);
    for (uint16_t i = 0; i < len; i++)
    {
        packet[i + 2] = data[i];
    }
    packet[len + 2] = checkbit;
    packet[len + 3] = PCK_END;
    // 添加换行符

    HAL_UART_Transmit(huart, packet, len + 4, HAL_MAX_DELAY);
}

/*
* @description: 按协议接收数据（阻塞方式）
* @param {UART_HandleTypeDef} *huart 串口句柄
* @param {uint8_t} *buffer 接收数据缓冲区指针
* @param {uint16_t} buffer_size 接收数据缓冲区大小
* @return {*}
*/
uint8_t bsp_UARTReceiveData(UART_HandleTypeDef *huart, uint8_t *buffer, uint16_t buffer_size)
{
    if (huart == NULL || buffer == NULL || buffer_size == 0)
    {
        return 1; // 无效参数，直接返回
    }

    uint8_t header;
    // 等待包头
    do
    {
        HAL_UART_Receive(huart, &header, 1, HAL_MAX_DELAY);
    } while (header != PCK_HEAD);

    uint8_t len;
    HAL_UART_Receive(huart, &len, 1, HAL_MAX_DELAY);
    if (len > buffer_size)
    {
        // 数据长度超过缓冲区大小，丢弃数据
        for (uint16_t i = 0; i < len + 2; i++) // +2 是校验和和包尾
        {
            uint8_t temp;
            HAL_UART_Receive(huart, &temp, 1, HAL_MAX_DELAY);
        }
        return 2;
    }

    HAL_UART_Receive(huart, buffer, len + 2, HAL_MAX_DELAY); // 接收数据、校验和和包尾

    // 验证包尾
    if (buffer[len + 1] != PCK_END)
    {
        return 3; // 包尾错误，丢弃数据
    }

    // 验证校验和   
    uint8_t received_checkbit = buffer[len];
    uint8_t calculated_checkbit = bsp_UART_CalculateChecksum(buffer, len);
    if (received_checkbit != calculated_checkbit)
    {
        return 4; // 校验和错误，丢弃数据
    }
    // 清除校验和和包尾
    buffer[len] = 0;
    buffer[len + 1] = 0;
    // 数据接收成功，数据已存储在 buffer 中
    return 0; // 成功
}

uint8_t buffer[128 + 2];// 临时缓冲区， +2 是校验和和包尾

/*
* @description: 按协议接收数据（DMA方式）
* @param {UART_HandleTypeDef} *huart 串口句柄
* @param {uint8_t} *buffer 接收数据缓冲区指针
* @param {uint16_t} buffer_size 接收数据缓冲区大小
* @return {*}
*/
uint8_t bsp_UARTReceiveData_DMA(UART_HandleTypeDef *huart, uint32_t data_size)
{
    if (huart == NULL || data_size <= 0)
    {
        return 1; // 无效参数，直接返回
    }
    // 启用DMA接收
    uart1_expected_data_length = data_size;
    // 发送握手信息，让对方开始发送数据
    __request_for_data(huart);
    // 先接收包头和包长度
    HAL_UART_Receive_DMA(huart, (uint8_t *)buffer, 2);
    return 0; // 成功
}

static uint16_t __get_data_length(UART_HandleTypeDef * huart)
{
    if(buffer[0] != PCK_HEAD)
    {
        // 重新发送握手请求等待包头和数据长度
        __request_for_data(huart);
        HAL_UART_Receive_DMA(huart, (uint8_t *)buffer, 2);
        return 0; // 丢弃数据
    }
    return buffer[1];
}

static uint8_t __check_receive_data(uint16_t data_length)
{
    // 检查数据长度
    if (data_length + 2 <= sizeof(buffer)) {
        // 验证包尾
        if (buffer[data_length + 1] == PCK_END) {
            // 验证校验和
            uint8_t received_checkbit = buffer[data_length];
            // 删除包尾和校验和
            // 创建零食buffer_copy, 长度为data_length
            uint8_t buffer_copy[PACK_MAX_SIZE];
            // 不足补0
            memset(buffer_copy, 0, PACK_MAX_SIZE);
            memcpy(buffer_copy, buffer, data_length);
            // 使用复制的没有包尾和校验和的buffer计算校验和
            uint8_t calculated_checkbit = bsp_UART_CalculateChecksum(buffer_copy, data_length);
            if (received_checkbit == calculated_checkbit) {
                // 校验成功，将数据放入队列
                Queue_Push(&uart1_pkg_queue, buffer_copy);
                return 0; // 成功
            }
        }
    }
    return 1; // 失败
}

// TODO:把中断回调函数放在这里
void HAL_UART_RxCpltCallback  ( UART_HandleTypeDef * huart) 
{
    // DMA接收完成后会调用这个回调函数
    // DMA接收完成后和中断接收完成都会调用这个回调函数
    // TODO: 改
    if(huart->Instance == USART1) // 判断是哪个串口触发的中断
    {
        static uint8_t receive_state = 0; // 0:等待包头和长度, 1:等待数据和校验和包尾
        static uint16_t data_length = 0; // 当前包的数据长度
        switch (receive_state) {
            case 0:
                data_length = __get_data_length(huart);
                if(data_length > 0) {
                    // 进入下一个接收状态
                    receive_state = 1;
                    // 接收数据和校验和包尾
                    HAL_UART_Receive_DMA(huart, (uint8_t *)buffer, data_length + 2);
                }
                // 包长度超过缓冲区大小，丢弃数据， 发送接收错误， 重新发送握手请求等待包头和数据长度
                else if(data_length > PACK_MAX_SIZE)
                {
                    // 重新发送握手请求等待包头和数据长度
                    __send_err_data(huart, "DATA_LENGTH_ERROR");
                    __request_for_data(huart);
                    HAL_UART_Receive_DMA(huart, (uint8_t *)buffer, 2);
                }
                break;
            case 1:
                // 接收完成，处理数据
                if(__check_receive_data(data_length) != 0)
                {
                    __request_for_data(huart);
                    __send_err_data(huart, "DATA_CHECK_ERROR");
                    // 重新发送握手请求等待包头和数据长度
                    receive_state = 0;
                    HAL_UART_Receive_DMA(huart, (uint8_t *)buffer, 2);
                    return;
                }
                // 计算剩余待接收数据
                uart1_expected_data_length -= data_length;
                // TODO: 包接收完全，退出
                if(uart1_expected_data_length <= 0)
                {
                    get_pck_complete_flag = 1;
                    return;
                }
                // 重置状态，准备接收下一个包
                receive_state = 0;
                data_length = 0;
                // 重新发送握手请求等待包头和数据长度
                __request_for_data(huart);
                HAL_UART_Receive_DMA(huart, (uint8_t *)buffer, 2);
                break;
        }

    }
}

