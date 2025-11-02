#pragma once

/**
 * Checks if `result` == `error_result`. 
 * If true, it logs the error and terminates the program.
 */
void check(int result, int error_result, const char* fmt, ...);

/**
 * Checks if `result` != `error_result`. 
 * If true, logs the error and terminates the program.
 */
void check_not(int result, int error_result, const char* fmt, ...);
