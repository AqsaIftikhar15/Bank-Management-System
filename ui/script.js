// ==========================================
// SECURE BANK — INTERACTION LAYER
// Handles all UI interactions and API calls
// ==========================================

// ====================
// GLOBAL VARIABLES
// ====================
let currentUser = null;
const API_BASE = '/api';

// ====================
// UTILITY FUNCTIONS
// ====================

// Show toast notification
function showToast(message, type = 'success') {
    const toast = document.createElement('div');
    toast.className = `toast ${type}`;

    const icons = {
        success: '✓',
        error: '✗',
        warning: '⚠'
    };

    toast.innerHTML = `
        <span class="toast-icon">${icons[type]}</span>
        <span class="toast-message">${message}</span>
        <button class="toast-close" onclick="this.parentElement.remove()">&times;</button>
    `;

    document.body.appendChild(toast);

    setTimeout(() => {
        toast.remove();
    }, 3500);
}

// Format currency
function formatCurrency(amount) {
    return `Rs ${parseFloat(amount).toFixed(2).replace(/\B(?=(\d{3})+(?!\d))/g, ',')}`;
}

// Format date
function formatDate(dateString) {
    const date = new Date(dateString);
    return date.toLocaleDateString('en-PK', {
        year: 'numeric',
        month: 'short',
        day: 'numeric',
        hour: '2-digit',
        minute: '2-digit'
    });
}

// Get transaction icon class
function getTransactionClass(type) {
    return type.toLowerCase();
}

// ====================
// AUTH CHECK
// ====================
function checkAuth() {
    const currentPage = window.location.pathname;
    if (currentPage.includes('dashboard.html') || currentPage.includes('history.html')) {
        const userStr = sessionStorage.getItem('currentUser');
        if (!userStr) {
            window.location.href = 'index.html';
            return false;
        }
        currentUser = JSON.parse(userStr);
    }
    return true;
}

// ====================
// LOGIN HANDLER
// ====================
function initLogin() {
    const loginForm = document.getElementById('loginForm');
    if (!loginForm) return;

    loginForm.addEventListener('submit', async function(e) {
        e.preventDefault();

        const accountNumber = document.getElementById('accountNumber').value;
        const pin = document.getElementById('pin').value;
        const errorDiv = document.getElementById('errorMessage');
        const submitBtn = loginForm.querySelector('button[type="submit"]');

        // Disable button to prevent double submit
        submitBtn.disabled = true;
        submitBtn.innerHTML = '<span class="btn-text">Signing in...</span>';

        // Hide previous errors and account info
        errorDiv.style.display = 'none';
        const accountInfo = document.getElementById('accountInfo');
        if (accountInfo) accountInfo.style.display = 'none';

        // Validate inputs
        if (!accountNumber || !pin) {
            errorDiv.textContent = 'Please fill in all fields';
            errorDiv.style.display = 'block';
            submitBtn.disabled = false;
            submitBtn.innerHTML = '<span class="btn-text">Sign In</span><span class="btn-icon"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12h14M12 5l7 7-7 7"/></svg></span>';
            return;
        }

        if (pin.length !== 4 || isNaN(pin)) {
            errorDiv.textContent = 'PIN must be 4 digits';
            errorDiv.style.display = 'block';
            submitBtn.disabled = false;
            submitBtn.innerHTML = '<span class="btn-text">Sign In</span><span class="btn-icon"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12h14M12 5l7 7-7 7"/></svg></span>';
            return;
        }

        try {
            const response = await fetch(`${API_BASE}/login`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({
                    accountNumber: parseInt(accountNumber),
                    pin: pin
                })
            });

            const data = await response.json();

            if (response.ok && data.success) {
                currentUser = data.user;
                sessionStorage.setItem('currentUser', JSON.stringify(data.user));
                showToast('Login successful! Redirecting...', 'success');
                setTimeout(() => {
                    window.location.href = 'dashboard.html';
                }, 500);
            } else {
                errorDiv.textContent = data.message || 'Invalid account number or PIN';
                errorDiv.style.display = 'block';
                submitBtn.disabled = false;
                submitBtn.innerHTML = '<span class="btn-text">Sign In</span><span class="btn-icon"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12h14M12 5l7 7-7 7"/></svg></span>';
            }
        } catch (error) {
            console.error('Login error:', error);
            errorDiv.textContent = 'Cannot connect to server. Make sure ATM is running.';
            errorDiv.style.display = 'block';
            submitBtn.disabled = false;
            submitBtn.innerHTML = '<span class="btn-text">Sign In</span><span class="btn-icon"><svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12h14M12 5l7 7-7 7"/></svg></span>';
        }
    });
}

// ====================
// REGISTRATION HANDLER
// ====================
function initRegistration() {
    const showRegisterBtn = document.getElementById('showRegisterBtn');
    const registerModal = document.getElementById('registerModal');
    const registerModalClose = document.getElementById('registerModalClose');
    const cancelRegisterBtn = document.getElementById('cancelRegisterBtn');
    const registerForm = document.getElementById('registerForm');

    if (!showRegisterBtn || !registerModal) return;

    // Show registration modal
    showRegisterBtn.addEventListener('click', function() {
        registerModal.style.display = 'flex';
    });

    // Close modal functions
    function closeRegisterModal() {
        registerModal.style.display = 'none';
        registerForm.reset();
        const errorDiv = document.getElementById('registerErrorMessage');
        if (errorDiv) errorDiv.style.display = 'none';
    }

    if (registerModalClose) {
        registerModalClose.addEventListener('click', closeRegisterModal);
    }

    if (cancelRegisterBtn) {
        cancelRegisterBtn.addEventListener('click', closeRegisterModal);
    }

    // Close modal when clicking backdrop
    registerModal.addEventListener('click', function(e) {
        if (e.target.classList.contains('modal-backdrop')) {
            closeRegisterModal();
        }
    });

    // Handle registration form submission
    registerForm.addEventListener('submit', async function(e) {
        e.preventDefault();

        const name = document.getElementById('registerName').value.trim();
        const pin = document.getElementById('registerPin').value;
        const confirmPin = document.getElementById('registerConfirmPin').value;
        const initialBalance = document.getElementById('registerBalance').value;
        const errorDiv = document.getElementById('registerErrorMessage');
        const submitBtn = registerForm.querySelector('button[type="submit"]');

        // Validate inputs
        if (!name || !pin || !confirmPin || !initialBalance) {
            errorDiv.textContent = 'Please fill in all fields';
            errorDiv.style.display = 'block';
            return;
        }

        if (name.length < 3) {
            errorDiv.textContent = 'Name must be at least 3 characters';
            errorDiv.style.display = 'block';
            return;
        }

        if (pin.length !== 4 || isNaN(pin)) {
            errorDiv.textContent = 'PIN must be 4 digits';
            errorDiv.style.display = 'block';
            return;
        }

        if (pin !== confirmPin) {
            errorDiv.textContent = 'PINs do not match';
            errorDiv.style.display = 'block';
            return;
        }

        // Disable button to prevent double submit
        submitBtn.disabled = true;
        submitBtn.textContent = 'Creating Account...';
        errorDiv.style.display = 'none';

        try {
            const response = await fetch(`${API_BASE}/register`, {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({
                    customerName: name,
                    pin: pin,
                    initialBalance: parseFloat(initialBalance)
                })
            });

            const data = await response.json();

            if (response.ok && data.success) {
                showToast('Account created successfully!', 'success');
                closeRegisterModal();

                // Auto-fill login form with new account
                document.getElementById('accountNumber').value = data.user.accountNumber;
                document.getElementById('pin').value = pin;

                // Show account info banner prominently
                const accountInfo = document.getElementById('accountInfo');
                document.getElementById('newAccountNumber').textContent = data.user.accountNumber;
                accountInfo.style.display = 'flex';

                showToast(`Name: ${data.user.customerName} | Balance: Rs ${data.user.balance.toFixed(2)}`, 'success');
            } else {
                errorDiv.textContent = data.message || 'Registration failed';
                errorDiv.style.display = 'block';
                submitBtn.disabled = false;
                submitBtn.textContent = 'Create Account';
            }
        } catch (error) {
            console.error('Registration error:', error);
            errorDiv.textContent = 'Cannot connect to server. Make sure ATM is running.';
            errorDiv.style.display = 'block';
            submitBtn.disabled = false;
            submitBtn.textContent = 'Create Account';
        }
    });
}

// ====================
// DASHBOARD HANDLERS
// ====================
function initDashboard() {
    // Load user data
    const userStr = sessionStorage.getItem('currentUser');
    if (!userStr) {
        window.location.href = 'index.html';
        return;
    }

    currentUser = JSON.parse(userStr);

    // Update UI with new DOM structure
    const userNameEl = document.getElementById('userName');
    const userAccountEl = document.getElementById('userAccount');
    const accountNumberEl = document.getElementById('accountNumber');
    const balanceEl = document.getElementById('balanceAmount');
    const avatarEl = document.getElementById('userAvatar');

    if (userNameEl) userNameEl.textContent = currentUser.customerName;
    if (userAccountEl) userAccountEl.textContent = `Acc: ${currentUser.accountNumber}`;
    if (accountNumberEl) accountNumberEl.textContent = currentUser.accountNumber;
    if (balanceEl) balanceEl.textContent = formatCurrency(currentUser.balance);
    
    // Set avatar initial
    if (avatarEl && currentUser.customerName) {
        avatarEl.textContent = currentUser.customerName.charAt(0).toUpperCase();
    }

    // Update current time
    updateTime();
    setInterval(updateTime, 1000);

    // Load stats and recent transactions
    loadRecentTransactions();
    loadDashboardStats();

    // Logout button
    const logoutBtn = document.getElementById('logoutBtn');
    if (logoutBtn) {
        logoutBtn.addEventListener('click', function() {
            sessionStorage.removeItem('currentUser');
            currentUser = null;
            showToast('Logged out successfully', 'success');
            setTimeout(() => {
                window.location.href = 'index.html';
            }, 500);
        });
    }

    // Action cards
    document.querySelectorAll('.action-card').forEach(card => {
        card.addEventListener('click', function() {
            const action = this.dataset.action;
            // History button navigates to history page
            if (action === 'history') {
                window.location.href = 'history.html';
            } else {
                openTransactionModal(action);
            }
        });
    });
}

// Update current time display
function updateTime() {
    const timeEl = document.getElementById('currentTime');
    if (timeEl) {
        const now = new Date();
        timeEl.textContent = now.toLocaleTimeString('en-PK', { 
            hour: '2-digit', 
            minute: '2-digit',
            second: '2-digit'
        });
    }
}

// Load dashboard stats
async function loadDashboardStats() {
    try {
        const response = await fetch(`${API_BASE}/transactions/${currentUser.accountNumber}`);
        const data = await response.json();

        if (data.transactions && data.transactions.length > 0) {
            const transactions = data.transactions;
            
            const totalDeposits = transactions
                .filter(tx => tx.type === 'DEPOSIT')
                .reduce((sum, tx) => sum + tx.amount, 0);
            
            const totalWithdrawals = transactions
                .filter(tx => tx.type === 'WITHDRAW' || tx.type === 'TRANSFER')
                .reduce((sum, tx) => sum + tx.amount, 0);

            const statDeposits = document.getElementById('statDeposits');
            const statWithdrawals = document.getElementById('statWithdrawals');
            const statCount = document.getElementById('statCount');

            if (statDeposits) statDeposits.textContent = formatCurrency(totalDeposits);
            if (statWithdrawals) statWithdrawals.textContent = formatCurrency(totalWithdrawals);
            if (statCount) statCount.textContent = transactions.length;
        }
    } catch (error) {
        console.error('Error loading stats:', error);
    }
}

// Load recent transactions
async function loadRecentTransactions() {
    try {
        const response = await fetch(`${API_BASE}/transactions/${currentUser.accountNumber}`);
        const data = await response.json();

        const container = document.getElementById('recentTransactions');

        if (data.transactions && data.transactions.length > 0) {
            // Show only last 5
            const recent = data.transactions.slice(0, 5);
            container.innerHTML = recent.map(tx => `
                <div class="transaction-item">
                    <div class="transaction-info">
                        <div class="transaction-icon ${getTransactionClass(tx.type)}">
                            <svg width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
                                ${tx.type === 'DEPOSIT' 
                                    ? '<path d="M12 2v20M17 5H9.5a3.5 3.5 0 0 0 0 7h5a3.5 3.5 0 0 1 0 7H6"/>' 
                                    : tx.type === 'WITHDRAW'
                                    ? '<path d="M12 2v20M6 12h12"/>'
                                    : '<path d="M16 3h5v5M8 21H3v-5M21 3l-9 9M3 21l9-9"/>'}
                            </svg>
                        </div>
                        <div class="transaction-details">
                            <h4>${tx.type}</h4>
                            <p>${formatDate(tx.timestamp)}</p>
                        </div>
                    </div>
                    <div class="transaction-amount">
                        <div class="amount ${tx.type === 'DEPOSIT' ? 'positive' : 'negative'}">
                            ${tx.type === 'DEPOSIT' ? '+' : '-'}${formatCurrency(tx.amount)}
                        </div>
                        <div class="balance">Bal: ${formatCurrency(tx.balanceAfter)}</div>
                    </div>
                </div>
            `).join('');
        } else {
            container.innerHTML = `
                <div class="empty-state">
                    <div class="empty-icon">
                        <svg width="48" height="48" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5">
                            <path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z"/>
                            <polyline points="16 12 12 8 8 12"/>
                        </svg>
                    </div>
                    <p>No recent transactions</p>
                    <small>Your activity will appear here</small>
                </div>
            `;
        }
    } catch (error) {
        console.error('Error loading transactions:', error);
    }
}

// ====================
// TRANSACTION MODAL
// ====================
let modal = null;
let modalTitle = null;
let modalClose = null;
let transactionForm = null;
let currentTransactionAction = null;
let isTransactionProcessing = false;

function initModal() {
    modal = document.getElementById('transactionModal');
    modalTitle = document.getElementById('modalTitle');
    modalClose = document.getElementById('modalClose');
    transactionForm = document.getElementById('transactionForm');

    if (modalClose) {
        modalClose.addEventListener('click', closeModal);
    }

    if (modal) {
        modal.addEventListener('click', function(e) {
            if (e.target.classList.contains('modal-backdrop')) {
                closeModal();
            }
        });
    }

    // SINGLE submit listener — set up ONCE, not per modal open
    if (transactionForm) {
        transactionForm.addEventListener('submit', async function(e) {
            e.preventDefault();
            if (isTransactionProcessing || !currentTransactionAction) return;
            isTransactionProcessing = true;
            await handleTransaction(currentTransactionAction);
            isTransactionProcessing = false;
        });
    }
}

function closeModal() {
    if (modal) {
        modal.style.display = 'none';
        transactionForm.innerHTML = '';
        currentTransactionAction = null;
        isTransactionProcessing = false;
    }
}

function openTransactionModal(action) {
    if (!modal) return;

    currentTransactionAction = action;
    modal.style.display = 'flex';
    transactionForm.innerHTML = '';

    const forms = {
        withdraw: {
            title: 'Withdraw Cash',
            subtitle: 'Select amount to withdraw',
            fields: `
                <div class="form-row">
                    <div class="form-group">
                        <label for="withdrawAmount">Amount (PKR)</label>
                        <input type="number" id="withdrawAmount" name="amount" min="100" placeholder="e.g. 5000" required>
                    </div>
                </div>
            `,
            submitText: 'Withdraw Funds'
        },
        deposit: {
            title: 'Deposit Cash',
            subtitle: 'Add funds to your account',
            fields: `
                <div class="form-row">
                    <div class="form-group">
                        <label for="depositAmount">Amount (PKR)</label>
                        <input type="number" id="depositAmount" name="amount" min="100" placeholder="e.g. 10000" required>
                    </div>
                </div>
            `,
            submitText: 'Deposit Funds'
        },
        transfer: {
            title: 'Transfer Money',
            subtitle: 'Send funds to another account',
            fields: `
                <div class="form-row">
                    <div class="form-group">
                        <label for="transferToAccount">Recipient Account</label>
                        <input type="number" id="transferToAccount" name="toAccount" placeholder="e.g. 1002" required>
                    </div>
                    <div class="form-group">
                        <label for="transferAmount">Amount (PKR)</label>
                        <input type="number" id="transferAmount" name="amount" min="100" placeholder="e.g. 2000" required>
                    </div>
                </div>
            `,
            submitText: 'Send Transfer'
        },
        fastcash: {
            title: 'Fast Cash',
            subtitle: 'Quick withdrawal — select amount',
            fields: `
                <div class="fast-cash-options">
                    <button type="button" class="fast-cash-btn" data-amount="500">Rs 500</button>
                    <button type="button" class="fast-cash-btn" data-amount="1000">Rs 1,000</button>
                    <button type="button" class="fast-cash-btn" data-amount="2000">Rs 2,000</button>
                    <button type="button" class="fast-cash-btn" data-amount="5000">Rs 5,000</button>
                    <button type="button" class="fast-cash-btn" data-amount="10000">Rs 10,000</button>
                    <button type="button" class="fast-cash-btn" data-amount="20000">Rs 20,000</button>
                </div>
                <input type="hidden" id="fastCashAmount" name="amount">
            `,
            submitText: 'Withdraw Now',
            extraSetup: () => {
                document.querySelectorAll('.fast-cash-btn').forEach(btn => {
                    btn.addEventListener('click', function() {
                        document.getElementById('fastCashAmount').value = this.dataset.amount;
                        document.querySelectorAll('.fast-cash-btn').forEach(b => {
                            b.classList.remove('selected');
                        });
                        this.classList.add('selected');
                    });
                });
            }
        },
        changepin: {
            title: 'Change PIN',
            subtitle: 'Update your security PIN',
            fields: `
                <div class="form-row">
                    <div class="form-group">
                        <label for="oldPin">Current PIN</label>
                        <input type="password" id="oldPin" name="oldPin" maxlength="4" pattern="[0-9]{4}" placeholder="••••" required>
                    </div>
                    <div class="form-group">
                        <label for="newPin">New PIN</label>
                        <input type="password" id="newPin" name="newPin" maxlength="4" pattern="[0-9]{4}" placeholder="••••" required>
                    </div>
                </div>
                <div class="form-row">
                    <div class="form-group">
                        <label for="confirmPin">Confirm New PIN</label>
                        <input type="password" id="confirmPin" name="confirmPin" maxlength="4" pattern="[0-9]{4}" placeholder="••••" required>
                    </div>
                </div>
            `,
            submitText: 'Update PIN'
        }
    };

    const formConfig = forms[action];
    if (!formConfig) return;

    if (modalTitle) modalTitle.textContent = formConfig.title;
    const subtitleEl = document.querySelector('.modal-subtitle');
    if (subtitleEl) subtitleEl.textContent = formConfig.subtitle;

    transactionForm.innerHTML = `
        ${formConfig.fields}
        <div class="form-actions">
            <button type="button" class="btn btn-ghost" onclick="closeModal()">Cancel</button>
            <button type="submit" class="btn btn-primary">${formConfig.submitText}</button>
        </div>
    `;

    if (formConfig.extraSetup) {
        formConfig.extraSetup();
    }
}

// Handle transaction submission
async function handleTransaction(action) {
    const formData = new FormData(transactionForm);
    let endpoint = '';
    let body = {};

    switch (action) {
        case 'withdraw':
            endpoint = `${API_BASE}/withdraw`;
            body = {
                accountNumber: currentUser.accountNumber,
                amount: parseFloat(formData.get('amount'))
            };
            break;

        case 'deposit':
            endpoint = `${API_BASE}/deposit`;
            body = {
                accountNumber: currentUser.accountNumber,
                amount: parseFloat(formData.get('amount'))
            };
            break;

        case 'transfer':
            endpoint = `${API_BASE}/transfer`;
            body = {
                fromAccount: currentUser.accountNumber,
                toAccount: parseInt(formData.get('toAccount')),
                amount: parseFloat(formData.get('amount'))
            };
            break;

        case 'fastcash':
            endpoint = `${API_BASE}/withdraw`;
            body = {
                accountNumber: currentUser.accountNumber,
                amount: parseFloat(formData.get('amount'))
            };
            break;

        case 'changepin':
            const newPin = formData.get('newPin');
            const confirmPin = formData.get('confirmPin');
            if (newPin !== confirmPin) {
                showToast('New PINs do not match', 'error');
                return;
            }
            endpoint = `${API_BASE}/changepin`;
            body = {
                accountNumber: currentUser.accountNumber,
                oldPin: formData.get('oldPin'),
                newPin: newPin,
                confirmPin: confirmPin
            };
            break;
    }

    try {
        const response = await fetch(endpoint, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(body)
        });

        const data = await response.json();

        if (response.ok && data.success) {
            showToast(data.message || 'Transaction successful', 'success');
            closeModal();

            if (data.user) {
                currentUser = data.user;
                sessionStorage.setItem('currentUser', JSON.stringify(currentUser));
                const balanceEl = document.getElementById('balanceAmount');
                if (balanceEl) {
                    balanceEl.textContent = formatCurrency(currentUser.balance);
                }
                // Update avatar initial if name changed
                const avatarEl = document.getElementById('userAvatar');
                if (avatarEl && currentUser.customerName) {
                    avatarEl.textContent = currentUser.customerName.charAt(0).toUpperCase();
                }
            }

            // Reload stats and recent transactions
            await loadRecentTransactions();
            await loadDashboardStats();
        } else {
            showToast(data.message || 'Transaction failed', 'error');
        }
    } catch (error) {
        console.error('Transaction error:', error);
        showToast('Connection error. Please try again.', 'error');
    } finally {
        isTransactionProcessing = false;
    }
}

// ====================
// HISTORY PAGE
// ====================
function initHistory() {
    const userStr = sessionStorage.getItem('currentUser');
    if (!userStr) {
        window.location.href = 'index.html';
        return;
    }

    currentUser = JSON.parse(userStr);

    const userNameEl = document.getElementById('userName');
    const accountNumberEl = document.getElementById('accountNumber');
    const currentBalanceEl = document.getElementById('currentBalance');

    if (userNameEl) userNameEl.textContent = currentUser.customerName;
    if (accountNumberEl) accountNumberEl.textContent = `Acc: ${currentUser.accountNumber}`;
    if (currentBalanceEl) currentBalanceEl.textContent = formatCurrency(currentUser.balance);

    loadAllTransactions();

    // Back button
    const backBtn = document.getElementById('backBtn');
    if (backBtn) {
        backBtn.addEventListener('click', function() {
            window.location.href = 'dashboard.html';
        });
    }

    // Filter button
    const applyFilter = document.getElementById('applyFilter');
    if (applyFilter) {
        applyFilter.addEventListener('click', function() {
            const filterType = document.getElementById('filterType').value;
            const filterDate = document.getElementById('filterDate').value;
            loadAllTransactions(filterType, filterDate);
        });
    }
}

// Load all transactions
async function loadAllTransactions(filterType = 'all', filterDate = '') {
    try {
        const response = await fetch(`${API_BASE}/transactions/${currentUser.accountNumber}`);
        const data = await response.json();

        if (data.transactions && data.transactions.length > 0) {
            let transactions = data.transactions;

            // Apply filters
            if (filterType !== 'all') {
                transactions = transactions.filter(tx => tx.type === filterType);
            }

            if (filterDate) {
                const filterDateObj = new Date(filterDate);
                transactions = transactions.filter(tx => {
                    const txDate = new Date(tx.timestamp);
                    return txDate.toDateString() === filterDateObj.toDateString();
                });
            }

            // Calculate totals
            const totalDeposits = transactions
                .filter(tx => tx.type === 'DEPOSIT')
                .reduce((sum, tx) => sum + tx.amount, 0);

            const totalWithdrawals = transactions
                .filter(tx => tx.type === 'WITHDRAW' || tx.type === 'TRANSFER')
                .reduce((sum, tx) => sum + tx.amount, 0);

            const totalDepEl = document.getElementById('totalDeposits');
            const totalWithEl = document.getElementById('totalWithdrawals');
            const txCountEl = document.getElementById('txCount');

            if (totalDepEl) totalDepEl.textContent = formatCurrency(totalDeposits);
            if (totalWithEl) totalWithEl.textContent = formatCurrency(totalWithdrawals);
            if (txCountEl) txCountEl.textContent = `${transactions.length} record${transactions.length !== 1 ? 's' : ''}`;

            // Render transactions
            const container = document.getElementById('transactionsList');

            if (transactions.length > 0) {
                container.innerHTML = transactions.map(tx => `
                    <div class="transaction-card">
                        <div class="left">
                            <div class="icon ${getTransactionClass(tx.type)}">
                                <svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2">
                                    ${tx.type === 'DEPOSIT' 
                                        ? '<path d="M12 2v20M17 5H9.5a3.5 3.5 0 0 0 0 7h5a3.5 3.5 0 0 1 0 7H6"/>' 
                                        : tx.type === 'WITHDRAW'
                                        ? '<path d="M12 2v20M6 12h12"/>'
                                        : '<path d="M16 3h5v5M8 21H3v-5M21 3l-9 9M3 21l9-9"/>'}
                                </svg>
                            </div>
                            <div class="details">
                                <h4>${tx.type}</h4>
                                <p>${formatDate(tx.timestamp)}</p>
                            </div>
                        </div>
                        <div class="right">
                            <span class="amount ${tx.type === 'DEPOSIT' ? 'positive' : 'negative'}">
                                ${tx.type === 'DEPOSIT' ? '+' : '-'}${formatCurrency(tx.amount)}
                            </span>
                            <span class="balance-after">Balance: ${formatCurrency(tx.balanceAfter)}</span>
                        </div>
                    </div>
                `).join('');
            } else {
                container.innerHTML = `
                    <div class="empty-state">
                        <div class="empty-icon">
                            <svg width="64" height="64" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5">
                                <path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z"/>
                                <polyline points="16 12 12 8 8 12"/>
                            </svg>
                        </div>
                        <p class="empty-text">No transactions found</p>
                        <small class="empty-subtext">Try adjusting your filters</small>
                    </div>
                `;
            }
        } else {
            const container = document.getElementById('transactionsList');
            if (container) {
                container.innerHTML = `
                    <div class="empty-state">
                        <div class="empty-icon">
                            <svg width="64" height="64" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.5">
                                <path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8z"/>
                                <polyline points="16 12 12 8 8 12"/>
                            </svg>
                        </div>
                        <p class="empty-text">No transactions found</p>
                        <small class="empty-subtext">Your transaction history will appear here</small>
                    </div>
                `;
            }
        }
    } catch (error) {
        console.error('Error loading transactions:', error);
    }
}

// ====================
// PAGE INITIALIZATION
// ====================
document.addEventListener('DOMContentLoaded', function() {
    const page = window.location.pathname;

    if (page.includes('index.html') || page === '/' || page.endsWith('/')) {
        checkAuth();
        initLogin();
        initRegistration();
    } else if (page.includes('dashboard.html')) {
        checkAuth();
        initDashboard();
        initModal();
    } else if (page.includes('history.html')) {
        checkAuth();
        initHistory();
    }
});
