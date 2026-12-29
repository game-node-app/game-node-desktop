# Design

## Decisions

### D1. The core asks again

`Desk.secret_get` answers `Unsupported` when no service runs and the private file has nothing. The core then asks again every 2
seconds for 60 seconds (`packages/engine/keyring.blood`). It waits only for what it expects: the session when there is a last
account, and a store with a saved account. A guest does not wait. The cloud lane reads its own secret, and calls the missing
keyring a lost connection for the same time. A sign-out during the wait cannot delete the session, so it says so.

Rejected:

- **Starting a certain keyring by its own name.** The name is private to that keyring and can change, and the app could take the
  place of the keyring that the user chose.
- **`libsecret`.** It uses the same standard name, so it has the same problem.
- **The secret portal.** It gives only a key: the app would have to encrypt, keep and move all sign-ins.
- **Waiting in the keeper.** It does not know the last account.

### D2. Only reading waits without a limit

Saving and deleting keep the limit of two minutes, because the end of the program waits for them. Reading ends when the user
answers or closes the window, or when the program behind the keyring changes or ends.

### D3. No service and no answer are different

The error of the bus says whether the service is missing. For other errors, the app looks whether the service has an owner. Only
without one may a secret go to the private file.

## Risks

- A keyring that nothing starts within the minute: the sign-in page shows and the last account is forgotten, as after a keyring
  without a session. A start with the keyring restores it.
- A sign-in that is saved while no keyring runs goes to the private file, as before.
