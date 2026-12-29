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

## Risks

- A guest with KWallet installed but switched off sees the library up to 3 seconds later.
