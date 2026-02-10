/*
 * Operating system kernel abstraction -- linked lists.
 *
 * Copyright (c) 2009-2015 The Linux Foundation. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted (subject to the limitations in the disclaimer
 * below) provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright notice,
 *      this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.

 * NO EXPRESS OR IMPLIED LICENSES TO ANY PARTYS PATENT RIGHTS ARE GRANTED BY
 * THIS LICENSE. THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
 * CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING,
 * BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
 * ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#ifndef __OSKA_LIST_H
#define __OSKA_LIST_H

#include <oska/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup list Linked Lists
 *
 * Generic linked list implementations suitable for all platforms.
 *
 *   - Circular, doubly-linked list (struct os_list).
 */

/**
 * A list node.
 *
 * This list node structure should be the first field within any
 * structure that is to be stored in a list.
 *
 * @see struct os_list
 * @ingroup list
 */
struct os_list_node {
	/**
	 * The pointer to the previous node in the list, or os_list_end()
	 * if the end of the list has been reached.
	 */
	struct os_list_node *prev;
	/**
	 * The pointer to the next node in the list, or os_list_end() if
	 * the end of the list has been reached.
	 */
	struct os_list_node *next;
};

/**
 * A circular, doubly-linked list of nodes.
 *
 * Structures to be stored in a list should contains a struct
 * os_list_node as the \e first field.
 * \code
 *   struct foo {
 *      struct os_list_node node;
 *      int bar;
 *      ...
 *   };
 * \endcode
 * Going to/from a struct foo to a list node is then simple.
 * \code
 *   struct os_list_node *node;
 *   struct foo *foo;
 *   [...]
 *   node = &foo->node;
 *   foo = (struct foo *)node
 * \endcode
 * Lists must be initialized with os_list_init() before adding nodes
 * with os_list_add_tail().  The node at the head of the list is
 * obtained with os_list_head().  Nodes are removed from the list with
 * os_list_del().
 *
 * A list can be interated from the head to the tail using:
 * \code
 *   struct os_list_node *node;
 *   for (node = os_list_head(list); node != os_list_end(list); node = node->next) {
 *      struct foo *foo = (struct foo *)node;
 *      ...
 *   }
 * \endcode
 *
 * In the above loop, the current list node cannot be removed (with
 * os_list_del()).  If this is required use this form of loop:
 * \code
 *   struct os_list_node *node, *next;
 *   for (node = os_list_head(list), next = node->next;
 *        node != os_list_end(list);
 *        node = next, next = node->next) {
 *      struct foo *foo = (struct foo *)node;
 *      ...
 *      os_list_del(node);
 *      ...
 *   }
 * \endcode
 *
 * A list can be be iterated in reverse order from the head to the
 * tail using:
 *
 * \code
 *   struct os_list_node *node;
 *   for (node = os_list_tail(list); node != os_list_end(list); node = node->prev) {
 *      struct foo *foo = (struct foo *)node;
 *      ...
 *   }
 * \endcode
 *
 * @ingroup list
 */
struct os_list {
	/**
	 * @internal
	 * The dummy node marking the end of the list.
	 */
	struct os_list_node head;
};

/**
 * Matching function for os_list_find().
 *
 * @param node The list node to check if it matches.
 * @param arg  The argument passed to os_list_find().
 *
 * @return true if node matches; false otherwise.
 *
 * @ingroup list
 */
typedef bool(*os_list_match_t)(struct os_list_node *node, void *arg);

/**
 * Function for os_list_for_each().
 *
 * @param node The list node to operate on.
 * @param arg  The argument passed to os_list_for_each().
 *
 * @ingroup list
 */
typedef void(*os_list_func_t)(struct os_list_node *node, void *arg);

void os_list_init(struct os_list *list);
int os_list_empty(struct os_list *list);
void os_list_add_tail(struct os_list *list, struct os_list_node *node);
void os_list_add_head(struct os_list *list, struct os_list_node *node);
void os_list_del(struct os_list_node *node);
struct os_list_node *os_list_head(struct os_list *list);
struct os_list_node *os_list_tail(struct os_list *list);
struct os_list_node *os_list_end(struct os_list *list);
struct os_list_node *os_list_find(struct os_list *list, os_list_match_t match, void *arg);
void os_list_for_each(struct os_list *list, os_list_func_t func, void *arg);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* #ifndef __OSKA_LIST_H */
