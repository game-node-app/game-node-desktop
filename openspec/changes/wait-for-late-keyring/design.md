# Design

## Decisions

### D1. Wait first, then start KWallet

KWallet can be started by `org.kde.secretservicecompat`. The app waits up to 3 seconds before it does that, because the
KWallet that the login of the computer starts has the password, and another one could take its place. Computers whose bus does
not know that name do not wait. Only the first call of a run waits, so a switched-off KWallet costs 3 seconds once.

### D2. Only reading waits without a limit

Saving and deleting keep the limit of two minutes, because the end of the program waits for them. Reading ends when the user
answers or closes the window, or when the program behind the keyring changes or ends.

### D3. No service and no answer are different

After a failed call, the app looks whether the service has an owner. Only without one may a secret go to the private file.

### D4. The core waits for other keyrings

`Desk.secret_get` answers `Unsupported` when no service runs and the private file has nothing. The core then asks again every 2
seconds for 60 seconds (`packages/engine/keyring.blood`). It waits only for what it expects: the session when there is a last
account, and a store with a saved account. A guest does not wait. Waiting in the keeper was rejected: it does not know the last
account. The cloud lane reads its own secret, and calls the missing keyring a lost connection for the same time.

A sign-out during the wait cannot delete the session, so it says so.

## Risks

- KeePassXC on Plasma: when it needs more than 3 seconds and the Secret Service of KWallet is on, the app starts KWallet,
  which can take the place of KeePassXC.
- After the minute the last account is forgotten, as after a keyring without a session. A start with the keyring restores it.
- A guest with KWallet installed but switched off sees the library up to 3 seconds later.
