/**
 * @file mylib_config.h
 * @brief Configuration for mylib library (test/development build)
 *
 * This is the actual configuration used when building and testing this library.
 *
 * In a real application, this file would be in the application's cfg/ directory,
 * NOT in the library repository.
 *
 * See config/mylib_config.h.template for available options and documentation.
 */

#ifndef MYLIB_CONFIG_H
#define MYLIB_CONFIG_H

/**
 * @name Behavior
 * @{
 */

/**
 * @def MYLIB_DIV_BY_ZERO_RETURN
 * @brief Value returned by divide() when the divisor is 0.
 *
 * For testing, the safe default value of 0 is used.
 */
#define MYLIB_DIV_BY_ZERO_RETURN 0

/** @} */

/**
 * @name Diagnostics
 * @{
 */

/**
 * @def MYLIB_ENABLE_ASSERTIONS
 * @brief Enable runtime assertions for parameter validation.
 *
 * Enabled during development and testing.
 */
#define MYLIB_ENABLE_ASSERTIONS

/**
 * @def MYLIB_CHECK_OVERFLOW
 * @brief Enable integer overflow detection in math operations.
 *
 * Disabled for performance during testing.
 */
/* #define MYLIB_CHECK_OVERFLOW */

/**
 * @def MYLIB_ENABLE_LOGGING
 * @brief Enable internal logging for debugging.
 *
 * Disabled: no logging framework in the test environment.
 */
/* #define MYLIB_ENABLE_LOGGING */

/** @} */

#endif /* MYLIB_CONFIG_H */
