# Smart Library Management System (SLMS)

## Overview
This project is a console-based Smart Library Management System (SLMS) developed for the COM5012 Object-Oriented Programming module.

The system demonstrates core object-oriented programming (OOP) principles such as encapsulation, inheritance, and polymorphism while simulating real-world library operations.

---

## Features

### User Roles

#### Member
- Login authentication
- Search books
- Borrow books
- Return books
- Reserve books

#### Librarian
- Login authentication
- Add books
- Remove books
- Generate overdue reports

---

## Core Functionalities

- Catalogue search by title or author
- Book status tracking (Available, Borrowed, Reserved)
- Borrowing system with a maximum limit of 5 books
- Returning system with automatic status updates
- Reservation system with 3-day expiry
- Time progression simulation (advance system days)
- Overdue book reporting

---

## OOP Concepts Used

- Encapsulation
- Inheritance
- Polymorphism
- Abstraction

---

## System Design

### Main Classes
- Book
- User
  - Member
  - Librarian
- LibrarySystem

### Key Behaviours
- Borrowing updates book status and due date
- Returning updates status depending on reservations
- Reservations expire after 3 days

---

## How to Run

1. Clone the repository:
   ```bash
   git clone https://github.com/your-username/slms.git
