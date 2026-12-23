/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file expect_code.hpp

File Description:
##  Check of the exact code of an exception
\**************************************************************/

#ifndef X_TESTS_TERM_EXPECT_CODE_H
    #define X_TESTS_TERM_EXPECT_CODE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Exception
    #include <utils/utils.hpp>  // utils::exception::IException, InternalCode
    #include <gtest/gtest.h>    // EXPECT_EQ, ADD_FAILURE

//----------------------------------------------------------------//
/* MACRO */

// The statement must throw an exception of libutils with this code
    #define EXPECT_CODE(statement, expected)                                                                \
    do {                                                                                                \
        try {                                                                                           \
            statement;                                                                                  \
            ADD_FAILURE() << "Expected an exception";                                                   \
        } catch (const utils::exception::IException& e) {                                               \
            EXPECT_EQ(e.getCode(), utils::exception::InternalCode::expected);                           \
        }                                                                                               \
    } while (false)

#endif /* X_TESTS_TERM_EXPECT_CODE_H */
