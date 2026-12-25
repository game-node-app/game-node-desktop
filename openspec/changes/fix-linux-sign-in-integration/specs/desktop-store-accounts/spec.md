## ADDED Requirements

### Requirement: Frames inside a store sign-in page

The host rule of the sign-in window SHALL be for the page of the window. A frame inside an allowed page SHALL load `https`
content of other hosts, such as a captcha. The window itself SHALL NOT show a page of a host that the manifest does not name,
and credentials SHALL be taken only from the origin of the manifest.

#### Scenario: A captcha of another host

- **WHEN** the sign-in page of a store shows a frame with a captcha from another host
- **THEN** the frame loads and the user can complete it

#### Scenario: A script moves the window

- **WHEN** a script sends the sign-in window to a host that the manifest does not name
- **THEN** that page is not shown, and the browser does not open it

#### Scenario: An address that is not https

- **WHEN** a frame opens an address that is neither `https` nor `about:blank`
- **THEN** it is not loaded
