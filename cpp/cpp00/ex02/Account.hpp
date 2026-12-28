// ************************************************************************** //
//                                                                            //
//                Account.hpp for GlobalBanksters United                //
//                Created on  : Thu Nov 20 19:43:15 1989                      //
//                Last update : Wed Jan 04 14:54:06 1992                      //
//                Made by : Brad "Buddy" McLane <bm@gbu.com>                  //
//                                                                            //
// ************************************************************************** //


#pragma once
#ifndef __ACCOUNT_H__
#define __ACCOUNT_H__

// ************************************************************************** //
//                               Account Class                                //
// ************************************************************************** //

/**
 * @brief Represents a bank account for GlobalBanksters United, tracking balances, deposits, and withdrawals.
 */
class Account {


public:

	typedef Account		t;

	/**
	 * @brief Get the total number of accounts.
	 * @return int Number of accounts.
	 */
	static int	getNbAccounts( void );

	/**
	 * @brief Get the total amount across all accounts.
	 * @return int Total amount.
	 */
	static int	getTotalAmount( void );

	/**
	 * @brief Get the total number of deposits across all accounts.
	 * @return int Total number of deposits.
	 */
	static int	getNbDeposits( void );

	/**
	 * @brief Get the total number of withdrawals across all accounts.
	 * @return int Total number of withdrawals.
	 */
	static int	getNbWithdrawals( void );

	/**
	 * @brief Displays overall account statistics and info for the bank.
	 */
	static void	displayAccountsInfos( void );

	/**
	 * @brief Construct a new Account object with an initial deposit.
	 * @param initial_deposit Initial deposit amount.
	 */
	Account( int initial_deposit );

	/**
	 * @brief Destroy the Account object.
	 */
	~Account( void );

	/**
	 * @brief Makes a deposit into the account.
	 * @param deposit Deposit amount.
	 */
	void	makeDeposit( int deposit );

	/**
	 * @brief Makes a withdrawal from the account.
	 * @param withdrawal Withdrawal amount.
	 * @return true if withdrawal was successful, false if refused due to insufficient funds.
	 */
	bool	makeWithdrawal( int withdrawal );

	/**
	 * @brief Checks current account balance.
	 * @return int Current amount.
	 */
	int		checkAmount( void ) const;

	/**
	 * @brief Displays status information for the individual account.
	 */
	void	displayStatus( void ) const;


private:

	static int	_nbAccounts;
	static int	_totalAmount;
	static int	_totalNbDeposits;
	static int	_totalNbWithdrawals;

	/**
	 * @brief Displays the current timestamp in format [YYYYMMDD_HHMMSS].
	 */
	static void	_displayTimestamp( void );

	int				_accountIndex;
	int				_amount;
	int				_nbDeposits;
	int				_nbWithdrawals;

	/**
	 * @brief Construct a new default Account object (private).
	 */
	Account( void );

};



// ************************************************************************** //
// vim: set ts=4 sw=4 tw=80 noexpandtab:                                      //
// -*- indent-tabs-mode:t;                                                   -*-
// -*- mode: c++-mode;                                                       -*-
// -*- fill-column: 75; comment-column: 75;                                  -*-
// ************************************************************************** //


#endif /* __ACCOUNT_H__ */
