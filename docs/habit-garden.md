# Habit Garden v1.1

Habit Garden is an offline daily habit tracker for Sticky Dachshund. Open it from launcher page two.

- **Today** shows unfinished habits. Choose **Plant a habit** to name it, select a flower, and set a bloom target of **1–365 completed days**. You can keep up to 15 habits, five per page. Tap a habit once per calendar day. Missed days leave progress intact.
- **Garden** shows active and completed habits. Tap a card to edit its name, bloom target, or flower without losing completed days. Raising the target above the days already completed brings the habit back to Today. **Delete habit** asks for confirmation before removing the habit and its progress. Past bouquets and stems already counted are preserved.
- **Bouquets** contains up to 104 monthly bouquets. At the start of a new calendar month, completed habits leave Garden and go into the previous month's bouquet. Open a bouquet to see its achieved habits. Unfinished habits carry on growing. Each monthly check-in adds a stem of its plant type. Months with no check-ins or completed habits produce no bouquet. Bouquets saved by earlier firmware keep their stem counts, since those versions did not record achieved-habit names.

The device calendar controls check-ins and harvests. The app detects month changes when opened or while running. Updating from earlier versions preserves existing habits, check-ins, and bouquet summaries. The app uses separate versioned NVS records for the garden and the existing onboard assets filesystem to store achieved-habit lists. If archive storage is unavailable, the app leaves completion data intact and reports the failure.

## Preview a bouquet

Open **Bouquets → Test bouquet** for a sample arrangement. Tap the bouquet or **Achieved habits** to see its sample list, then choose **Back → Exit test**. Test mode uses sample data in memory and pauses calendar processing while open. It leaves the device clock, habits, and saved bouquets untouched.

## Planned for v1.1.2

Add optional microSD backup and a way to browse saved Habit Garden data from the card. The current version keeps records on the device.

## Verification

Run `./tools/run_host_tests.sh` for the state, migration, touch, and Canvas tests. Physical testing is still needed for display refresh, on-device archive initialization, and persistence across restarts.
