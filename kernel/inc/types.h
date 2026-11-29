//===================================================================================================================
//!
//! @file   types.h
//! @brief  This header contains the fundamental custom types used by the kernel.
//! @copyright      Copyright (c)  2025-2026 -- Adam Clark; See LICENSE.md
//! @details
//!
//! |    Date     | Tracker | Version | Pgmr | Description                                                       |
//! | ----------- | ------- | ------- | ---- | ----------------------------------------------------------------- |
//! | 2025-Sep-28 |  #619   |  0.0.0  | ADCL | Initial version                                                   |
//! | 2026-Nov-28 |  gh#11  |  0.0.0  | ADCL | Revisit the types based on "best practices" from The Minix Book   |
//!
//===================================================================================================================



//-----------------------------------------------------------------------------------
//! @brief The addr64_t type is used to clarify an address from a number data element
//! @details The addr64_t type is deprecated as too general.  It needs to be
//! replaced with several other types and the kernel cleaned up.
//! @deprecated More to come.
//-----------------------------------------------------------------------------------
typedef uint64_t addr64_t;



//---------------------------------------------------------------------------
//! @brief stdint.h does not have a uint128_t type.
//! @details The uint128_t type is deprecated as too general.  It needs to be
//! replaced with several other types and the kernel cleaned up.
//! @deprecated More to come.
//---------------------------------------------------------------------------
typedef unsigned __int128 uint128_t;



//----------------------------------------------------------------------------------------
//! @brief A placeholder type for an 8-bit number.
//! @details This type is only a place holder for something that is not yet defined herein
//! but is expected to have a specific size.  These may appear in structures, parameters,
//! and return types, but are all expected to be replaced as the types become defined.
//! @note This type is not expected to make it to the final kernel
//----------------------------------------------------------------------------------------
typedef uint8_t undefined8_t;



//----------------------------------------------------------------------------------------
//! @brief A placeholder type for a 16-bit number.
//! @details This type is only a place holder for something that is not yet defined herein
//! but is expected to have a specific size.  These may appear in structures, parameters,
//! and return types, but are all expected to be replaced as the types become defined.
//! @note This type is not expected to make it to the final kernel
//----------------------------------------------------------------------------------------
typedef uint16_t undefined16_t;



//----------------------------------------------------------------------------------------
//! @brief A placeholder type for a 32-bit number.
//! @details This type is only a place holder for something that is not yet defined herein
//! but is expected to have a specific size.  These may appear in structures, parameters,
//! and return types, but are all expected to be replaced as the types become defined.
//! @note This type is not expected to make it to the final kernel
//----------------------------------------------------------------------------------------
typedef uint32_t undefined32_t;



//----------------------------------------------------------------------------------------
//! @brief A placeholder type for a 64-bit number.
//! @details This type is only a place holder for something that is not yet defined herein
//! but is expected to have a specific size.  These may appear in structures, parameters,
//! and return types, but are all expected to be replaced as the types become defined.
//! @note This type is not expected to make it to the final kernel
//----------------------------------------------------------------------------------------
typedef uint64_t undefined64_t;



