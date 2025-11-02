#pragma once 

constexpr int DEFAULT_PORT = 9999;
constexpr int DEFAULT_BACKLOG_CAPACITY = 5;
constexpr const char* COMMAND_QUIT = ".q\n";
constexpr const char* MESSAGE_INSERT_NICK = "Insert nickname:";
constexpr const char* MESSAGE_SERVER_FULL = "Server is full, come back later.\0";
constexpr const char* MESSAGE_INSERT_TASK = "Task? (p - producer, c - consumer)";
constexpr const char* TASK_PRODUCER = "p";
constexpr const char* TASK_CONSUMER = "c";
constexpr const char* ERROR_MESSAGE_INSERT_TASK = "Wrong task input";
constexpr const char* MESSAGE_ACK = "OK\n";
constexpr const char* COMMAND_SHOW_QUEUE = ".queue\n";
